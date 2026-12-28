/**
 * @file window.c
 * @brief X11 backend for `lh/os/system/window.h`.
 *
 * Windows has a message queue per thread and a window procedure per window. X
 * has one connection to a server and a stream of events on it, so the parts
 * Windows does for us are done here: the tick is a deadline per window that the
 * pump waits for, and a window that is disabled for a modal child simply has its
 * input dropped.
 *
 * Core Xlib only, plus the EWMH hints every current window manager reads
 * (`_NET_WM_NAME`, `_NET_WM_ICON`, `_NET_WM_STATE`, `_NET_WM_MOVERESIZE`,
 * `_NET_WORKAREA`) and `_MOTIF_WM_HINTS` for a window that draws its own frame.
 */

#include <lh/core/assert/runtime.h>
#include <lh/core/attribute/unused.h>
#include <lh/core/char/map.h>
#include <lh/core/draw/image/scale.h>
#include <lh/core/memory.h>
#include <lh/os/alloc.h>
#include <lh/os/system/posix/input.h>
#include <lh/os/system/posix/key.h>
#include <lh/os/system/posix/window.h>
#include <lh/os/system/posix/window/corner.h>
#include <lh/os/system/posix/window/glue.h>
#include <lh/os/system/posix/window/pump.h>
#include <lh/os/system/posix/window/shape.h>
#include <lh/os/system/window.h>
#include <lh/os/tick.h>
#include <lh/os/window.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/return.h>

#include <poll.h>

/** How long an open waits for the window to be on the screen. */
#define LH_OS_SYSTEM_POSIX_WINDOW_MAP_WAIT_MS 1000

/** The largest side of an icon given to the window manager: what its switcher shows, and
   what fits a request. */
#define LH_OS_SYSTEM_POSIX_WINDOW_ICON_MAX 128U

/** @{ */
/** `_NET_WM_MOVERESIZE` directions. */
#define LH_OS_SYSTEM_POSIX_MOVERESIZE_TOP_LEFT 0L
#define LH_OS_SYSTEM_POSIX_MOVERESIZE_TOP 1L
#define LH_OS_SYSTEM_POSIX_MOVERESIZE_TOP_RIGHT 2L
#define LH_OS_SYSTEM_POSIX_MOVERESIZE_RIGHT 3L
#define LH_OS_SYSTEM_POSIX_MOVERESIZE_BOTTOM_RIGHT 4L
#define LH_OS_SYSTEM_POSIX_MOVERESIZE_BOTTOM 5L
#define LH_OS_SYSTEM_POSIX_MOVERESIZE_BOTTOM_LEFT 6L
#define LH_OS_SYSTEM_POSIX_MOVERESIZE_LEFT 7L
#define LH_OS_SYSTEM_POSIX_MOVERESIZE_MOVE 8L
/** @} */

/* -- The connection --------------------------------------------------------
   One per process, opened by the first window and kept: the pump is one thread's,
   as it is on Windows, and reconnecting for every window that opens would buy
   nothing but round trips. */

/** libX11, once loaded. */
static const lh_os_system_posix_x11_t *lh_os_system_posix_x;
/** The connection to the X server; null until the first window opens. */
static lh_os_system_posix_display_t *lh_os_system_posix_display;
/** The default screen. */
static int lh_os_system_posix_screen;
/** The root window of ::lh_os_system_posix_screen. */
static lh_os_system_posix_xid_t lh_os_system_posix_root;
/** Every open window of ours, linked through `next`. */
static lh_os_system_posix_window_t *lh_os_system_posix_windows;
/** Set by a quit request; ends the pump. */
static lh_bool_t lh_os_system_posix_quit;
/** -1 not asked yet, 0 the server has no SHAPE, 1 it has. */
static int lh_os_system_posix_shape = -1;
/** The keycode of the key release last skipped as an auto-repeat, `0` for none: the
   press that follows it is that key repeating (X keycodes start at 8). */
static lh_u32_t lh_os_system_posix_repeat_keycode;

/** @{ */
/** Atoms interned once by ::lh_os_system_posix_connect, named as the protocol names them. */
static lh_os_system_posix_xid_t lh_os_system_posix_atom_wm_protocols;
static lh_os_system_posix_xid_t lh_os_system_posix_atom_wm_delete_window;
static lh_os_system_posix_xid_t lh_os_system_posix_atom_net_wm_name;
static lh_os_system_posix_xid_t lh_os_system_posix_atom_utf8_string;
static lh_os_system_posix_xid_t lh_os_system_posix_atom_net_wm_state;
static lh_os_system_posix_xid_t lh_os_system_posix_atom_net_wm_state_max_vert;
static lh_os_system_posix_xid_t lh_os_system_posix_atom_net_wm_state_max_horz;
static lh_os_system_posix_xid_t lh_os_system_posix_atom_net_wm_state_above;
static lh_os_system_posix_xid_t lh_os_system_posix_atom_net_wm_icon;
static lh_os_system_posix_xid_t lh_os_system_posix_atom_net_workarea;
static lh_os_system_posix_xid_t lh_os_system_posix_atom_net_wm_moveresize;
static lh_os_system_posix_xid_t lh_os_system_posix_atom_motif_wm_hints;

/** @} */

/** Xlib's default error handler prints and calls exit(). A window that is already
   gone when a request about it arrives -- the window manager closed it a moment
   before -- is not a reason to end the program, so errors are dropped here. */
int
lh_os_system_posix_on_error(lh_os_system_posix_display_t *display,
                            lh_os_system_posix_xerror_event_t *error)
{
    LH_ATTRIBUTE_UNUSED(display);
    LH_ATTRIBUTE_UNUSED(error);
    return 0;
}

/** Open the X connection once per process, and intern the atoms; false without a server. */
lh_bool_t
lh_os_system_posix_connect(void)
{
    const lh_os_system_posix_x11_t *x;

    lh_return_if(lh_null_ne(lh_os_system_posix_display), lh_bool_true);
    x = lh_os_system_posix_x11_load();
    lh_return_if(lh_null_eq(x), lh_bool_false);
    /* NULL is $DISPLAY. No server, no $DISPLAY, no permission: no window, and the
       caller is told so by an invalid handle. */
    lh_os_system_posix_display = x->XOpenDisplay(lh_null);
    lh_return_if(lh_null_eq(lh_os_system_posix_display), lh_bool_false);
    lh_os_system_posix_x = x;
    LH_ATTRIBUTE_UNUSED(x->XSetErrorHandler(lh_os_system_posix_on_error));
    lh_os_system_posix_screen = x->XDefaultScreen(lh_os_system_posix_display);
    lh_os_system_posix_root = x->XRootWindow(lh_os_system_posix_display, lh_os_system_posix_screen);
    lh_os_system_posix_atom_wm_protocols =
        x->XInternAtom(lh_os_system_posix_display, "WM_PROTOCOLS", 0);
    lh_os_system_posix_atom_wm_delete_window =
        x->XInternAtom(lh_os_system_posix_display, "WM_DELETE_WINDOW", 0);
    lh_os_system_posix_atom_net_wm_name =
        x->XInternAtom(lh_os_system_posix_display, "_NET_WM_NAME", 0);
    lh_os_system_posix_atom_utf8_string =
        x->XInternAtom(lh_os_system_posix_display, "UTF8_STRING", 0);
    lh_os_system_posix_atom_net_wm_state =
        x->XInternAtom(lh_os_system_posix_display, "_NET_WM_STATE", 0);
    lh_os_system_posix_atom_net_wm_state_max_vert =
        x->XInternAtom(lh_os_system_posix_display, "_NET_WM_STATE_MAXIMIZED_VERT", 0);
    lh_os_system_posix_atom_net_wm_state_max_horz =
        x->XInternAtom(lh_os_system_posix_display, "_NET_WM_STATE_MAXIMIZED_HORZ", 0);
    lh_os_system_posix_atom_net_wm_state_above =
        x->XInternAtom(lh_os_system_posix_display, "_NET_WM_STATE_ABOVE", 0);
    lh_os_system_posix_atom_net_wm_icon =
        x->XInternAtom(lh_os_system_posix_display, "_NET_WM_ICON", 0);
    lh_os_system_posix_atom_net_workarea =
        x->XInternAtom(lh_os_system_posix_display, "_NET_WORKAREA", 0);
    lh_os_system_posix_atom_net_wm_moveresize =
        x->XInternAtom(lh_os_system_posix_display, "_NET_WM_MOVERESIZE", 0);
    lh_os_system_posix_atom_motif_wm_hints =
        x->XInternAtom(lh_os_system_posix_display, "_MOTIF_WM_HINTS", 0);
    return lh_bool_true;
}

/* -- Windows of ours -------------------------------------------------------
   A handle is a pointer to one of these, and every call checks it is still in the
   list: an event or a call for a window that has gone finds nothing and does
   nothing, rather than reading freed memory. */

/** Our window behind @p handle, or ::lh_null when it is not (or no longer) one. */
lh_os_system_posix_window_t *
lh_os_system_posix_window_find(lh_os_system_window_handle_t handle)
{
    lh_os_system_posix_window_t *window;

    for (window = lh_os_system_posix_windows; lh_null_ne(window);
         window = lh_os_system_posix_window_get_next(window))
    {
        lh_return_if(lh_ptr_rcast(lh_void, window) == handle, window);
    }
    return lh_null;
}

/** Our window with X id @p xid, or ::lh_null. */
lh_os_system_posix_window_t *
lh_os_system_posix_window_find_xid(lh_os_system_posix_xid_t xid)
{
    lh_os_system_posix_window_t *window;

    for (window = lh_os_system_posix_windows; lh_null_ne(window);
         window = lh_os_system_posix_window_get_next(window))
    {
        lh_return_if(lh_os_system_posix_window_get_window(window) == xid, window);
    }
    return lh_null;
}

/** Take @p self out of the list of open windows. */
lh_void
lh_os_system_posix_window_unlist(lh_os_system_posix_window_t *self)
{
    lh_os_system_posix_window_t **at;

    for (at = lh_addr_of(lh_os_system_posix_windows); lh_null_ne(lh_ptr_deref(at));
         at = lh_addr_of((lh_ptr_deref(at))->next))
    {
        if (lh_ptr_deref(at) == self)
        {
            lh_ptr_deref(at) = lh_os_system_posix_window_get_next(self);
            return;
        }
    }
}

int
lh_os_system_posix_corner_rows(lh_os_system_posix_xrectangle_t *rows, int width, int height,
                               int radius)
{
    int count = 0;

    for (int row = 0; lh_math_lt(row, radius); ++row)
    {
        const int inset = lh_os_window_corner_inset(radius, row);

        rows[count].x = lh_cast_static(short, inset);
        rows[count].y = lh_cast_static(short, row);
        rows[count].width = lh_cast_static(unsigned short, (width - 2 * inset));
        rows[count].height = 1U;
        ++count;
        rows[count].x = lh_cast_static(short, inset);
        rows[count].y = lh_cast_static(short, (height - 1 - row));
        rows[count].width = lh_cast_static(unsigned short, (width - 2 * inset));
        rows[count].height = 1U;
        ++count;
    }
    rows[count].x = 0;
    rows[count].y = lh_cast_static(short, radius);
    rows[count].width = lh_cast_static(unsigned short, width);
    rows[count].height = lh_cast_static(unsigned short, (height - 2 * radius));
    return count + 1;
}

/** libXext, when there is one and the server has SHAPE; ::lh_null otherwise. The server
   is asked once. */
const lh_os_system_posix_xext_t *
lh_os_system_posix_get_shape_ext(void)
{
    const lh_os_system_posix_xext_t *ext = lh_os_system_posix_xext_load();

    lh_return_if(lh_null_eq(ext), lh_null);
    if (lh_os_system_posix_shape < 0)
    {
        int event_base = 0;
        int error_base = 0;

        lh_os_system_posix_shape =
            ext->XShapeQueryExtension(lh_os_system_posix_display, lh_addr_of(event_base),
                                      lh_addr_of(error_base)) != 0
                ? 1
                : 0;
    }
    return lh_os_system_posix_shape != 0 ? ext : lh_null;
}

/** Cut the window's corners round, or give it back its rectangle. The shape is the
   window's, of the size it was cut at, so it is cut again on every resize -- and
   taken off while the window is maximized, as a maximized window has no corners
   on any desktop. Without the SHAPE extension the corners simply stay square.

   SHAPE takes the corners off and lets a click there fall through. */
lh_void
lh_os_system_posix_window_cut(lh_os_system_posix_window_t *self)
{
    const lh_os_system_posix_xext_t *ext = lh_os_system_posix_get_shape_ext();
    const int radius = lh_os_window_corner_clamp(
        lh_os_system_posix_window_get_corner(self), lh_os_system_posix_window_get_width(self),
        lh_os_system_posix_window_get_height(self), lh_os_system_posix_window_is_maximized(self));

    lh_return_if(lh_null_eq(ext));
    /* A translucent window has the shape of its pixels (window_shape). */
    lh_return_if(self->translucent);
    if (radius <= 0)
    {
        ext->XShapeCombineMask(lh_os_system_posix_display,
                               lh_os_system_posix_window_get_window(self),
                               LH_OS_SYSTEM_POSIX_X_SHAPE_BOUNDING, 0, 0, LH_OS_SYSTEM_POSIX_X_NONE,
                               LH_OS_SYSTEM_POSIX_X_SHAPE_SET);
        return;
    }
    lh_os_system_posix_xrectangle_t rows[2 * LH_OS_WINDOW_CORNER_MAX + 1];
    ext->XShapeCombineRectangles(
        lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
        LH_OS_SYSTEM_POSIX_X_SHAPE_BOUNDING, 0, 0, rows,
        lh_os_system_posix_corner_rows(rows, lh_os_system_posix_window_get_width(self),
                                       lh_os_system_posix_window_get_height(self), radius),
        LH_OS_SYSTEM_POSIX_X_SHAPE_SET, LH_OS_SYSTEM_POSIX_X_SHAPE_UNSORTED);
}

/** Whether the window manager has the window maximized: both halves of
   `_NET_WM_STATE_MAXIMIZED` in its `_NET_WM_STATE`. */
lh_bool_t
lh_os_system_posix_window_read_maximized(const lh_os_system_posix_window_t *self)
{
    const lh_os_system_posix_x11_t *x = lh_os_system_posix_x;
    lh_os_system_posix_xid_t type = LH_OS_SYSTEM_POSIX_X_NONE;
    int format = 0;
    unsigned long count = 0UL;
    unsigned long after = 0UL;
    lh_byte_ptr data = lh_null;
    lh_bool_t vertical = lh_bool_false;
    lh_bool_t horizontal = lh_bool_false;

    if (x->XGetWindowProperty(
            lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
            lh_os_system_posix_atom_net_wm_state, 0L, 64L, 0, LH_OS_SYSTEM_POSIX_X_XA_ATOM,
            lh_addr_of(type), lh_addr_of(format), lh_addr_of(count), lh_addr_of(after),
            lh_addr_of(data)) != LH_OS_SYSTEM_POSIX_X_SUCCESS)
    {
        return lh_bool_false;
    }
    if (lh_null_ne(data))
    {
        /* Format 32 comes back as `long`s whatever the width of a long is. */
        const lh_os_system_posix_xid_t *atoms = lh_ptr_rcast(const lh_os_system_posix_xid_t, data);

        for (unsigned long i = 0UL; format == 32 && i < count; ++i)
        {
            vertical =
                atoms[i] == lh_os_system_posix_atom_net_wm_state_max_vert ? lh_bool_true : vertical;
            horizontal = atoms[i] == lh_os_system_posix_atom_net_wm_state_max_horz ? lh_bool_true
                                                                                   : horizontal;
        }
        LH_ATTRIBUTE_UNUSED(x->XFree(data));
    }
    return vertical && horizontal ? lh_bool_true : lh_bool_false;
}

/** The usable part of the screen -- without panels and docks -- from
   `_NET_WORKAREA`, or the whole screen when the window manager does not say. */
lh_void
lh_os_system_posix_workarea(int *x, int *y, int *width, int *height)
{
    const lh_os_system_posix_x11_t *xlib = lh_os_system_posix_x;
    lh_os_system_posix_xid_t type = LH_OS_SYSTEM_POSIX_X_NONE;
    int format = 0;
    unsigned long count = 0UL;
    unsigned long after = 0UL;
    lh_byte_ptr data = lh_null;

    lh_ptr_deref(x) = 0;
    lh_ptr_deref(y) = 0;
    lh_ptr_deref(width) =
        xlib->XDisplayWidth(lh_os_system_posix_display, lh_os_system_posix_screen);
    lh_ptr_deref(height) =
        xlib->XDisplayHeight(lh_os_system_posix_display, lh_os_system_posix_screen);
    if (xlib->XGetWindowProperty(lh_os_system_posix_display, lh_os_system_posix_root,
                                 lh_os_system_posix_atom_net_workarea, 0L, 4L, 0,
                                 LH_OS_SYSTEM_POSIX_X_XA_CARDINAL, lh_addr_of(type),
                                 lh_addr_of(format), lh_addr_of(count), lh_addr_of(after),
                                 lh_addr_of(data)) != LH_OS_SYSTEM_POSIX_X_SUCCESS)
    {
        return;
    }
    if (lh_null_ne(data))
    {
        const long *area = lh_ptr_rcast(const long, data);

        /* The first desktop's area: x, y, width, height. */
        if (format == 32 && count >= 4UL && area[2] > 0 && area[3] > 0)
        {
            lh_ptr_deref(x) = lh_cast_static(int, area[0]);
            lh_ptr_deref(y) = lh_cast_static(int, area[1]);
            lh_ptr_deref(width) = lh_cast_static(int, area[2]);
            lh_ptr_deref(height) = lh_cast_static(int, area[3]);
        }
        LH_ATTRIBUTE_UNUSED(xlib->XFree(data));
    }
}

/** Ask the window manager for something about @p self: the message @p type of EWMH, with
   its @p data, which holds 5. */
lh_void
lh_os_system_posix_window_request(const lh_os_system_posix_window_t *self,
                                  lh_os_system_posix_xid_t type, const long *data)
{
    lh_os_system_posix_xevent_t event;

    lh_memory_set(lh_addr_of(event), sizeof(event), 0);
    event.client.type = LH_OS_SYSTEM_POSIX_X_CLIENT_MESSAGE;
    event.client.window = lh_os_system_posix_window_get_window(self);
    event.client.message_type = type;
    event.client.format = 32;
    for (int i = 0; i < 5; ++i)
    {
        event.client.data[i] = data[i];
    }
    LH_ATTRIBUTE_UNUSED(
        lh_os_system_posix_x->XSendEvent(lh_os_system_posix_display, lh_os_system_posix_root, 0,
                                         LH_OS_SYSTEM_POSIX_X_SUBSTRUCTURE_REDIRECT_MASK |
                                             LH_OS_SYSTEM_POSIX_X_SUBSTRUCTURE_NOTIFY_MASK,
                                         lh_addr_of(event)));
}

/** Hand a press on the caller's own chrome to the window manager, which moves or
   resizes the window as if its own frame had been pressed. The press already
   grabbed the pointer for us, and the window manager cannot take it while we
   hold it. */
lh_bool_t
lh_os_system_posix_window_begin_moveresize(lh_os_system_posix_window_t *self,
                                           lh_os_window_zone_t zone, int x_root, int y_root)
{
    long direction;

    switch (zone)
    {
    case lh_os_window_zone_caption:
        direction = LH_OS_SYSTEM_POSIX_MOVERESIZE_MOVE;
        break;
    case lh_os_window_zone_left:
        direction = LH_OS_SYSTEM_POSIX_MOVERESIZE_LEFT;
        break;
    case lh_os_window_zone_right:
        direction = LH_OS_SYSTEM_POSIX_MOVERESIZE_RIGHT;
        break;
    case lh_os_window_zone_top:
        direction = LH_OS_SYSTEM_POSIX_MOVERESIZE_TOP;
        break;
    case lh_os_window_zone_bottom:
        direction = LH_OS_SYSTEM_POSIX_MOVERESIZE_BOTTOM;
        break;
    case lh_os_window_zone_top_left:
        direction = LH_OS_SYSTEM_POSIX_MOVERESIZE_TOP_LEFT;
        break;
    case lh_os_window_zone_top_right:
        direction = LH_OS_SYSTEM_POSIX_MOVERESIZE_TOP_RIGHT;
        break;
    case lh_os_window_zone_bottom_left:
        direction = LH_OS_SYSTEM_POSIX_MOVERESIZE_BOTTOM_LEFT;
        break;
    case lh_os_window_zone_bottom_right:
        direction = LH_OS_SYSTEM_POSIX_MOVERESIZE_BOTTOM_RIGHT;
        break;
    case lh_os_window_zone_client:
    default:
        return lh_bool_false;
    }
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XUngrabPointer(lh_os_system_posix_display,
                                                             LH_OS_SYSTEM_POSIX_X_CURRENT_TIME));
    const long data[5] = {x_root, y_root, direction,
                          lh_cast_static(long, LH_OS_SYSTEM_POSIX_X_BUTTON_LEFT),
                          1L /* source: an application */};

    lh_os_system_posix_window_request(self, lh_os_system_posix_atom_net_wm_moveresize, data);
    return lh_bool_true;
}

/** A key release that X sends only because the key is auto-repeating: the next
   event is a press of the same key at the same moment. Windows repeats a held key
   as presses with no releases between them, and an event stream does the same: the
   release is dropped and the press is marked ::LH_INPUT_FLAG_REPEAT. */
lh_bool_t
lh_os_system_posix_is_repeat(const lh_os_system_posix_xevent_t *release)
{
    lh_return_if(lh_os_system_posix_x->XEventsQueued(
                     lh_os_system_posix_display, LH_OS_SYSTEM_POSIX_X_QUEUED_AFTER_READING) == 0,
                 lh_bool_false);
    lh_os_system_posix_xevent_t next;
    LH_ATTRIBUTE_UNUSED(
        lh_os_system_posix_x->XPeekEvent(lh_os_system_posix_display, lh_addr_of(next)));
    return next.type == LH_OS_SYSTEM_POSIX_X_KEY_PRESS && next.key.window == release->key.window &&
                   next.key.keycode == release->key.keycode && next.key.time == release->key.time
               ? lh_bool_true
               : lh_bool_false;
}

/** Whether the top-left corner of the window is anywhere a person could see it. */
lh_bool_t
lh_os_system_posix_window_is_placed(const lh_os_system_posix_window_t *self)
{
    const lh_os_system_posix_x11_t *x = lh_os_system_posix_x;
    lh_os_system_posix_xid_t child = LH_OS_SYSTEM_POSIX_X_NONE;
    int at_x = 0;
    int at_y = 0;

    lh_return_if(x->XTranslateCoordinates(lh_os_system_posix_display,
                                          lh_os_system_posix_window_get_window(self),
                                          lh_os_system_posix_root, 0, 0, lh_addr_of(at_x),
                                          lh_addr_of(at_y), lh_addr_of(child)) == 0,
                 lh_bool_false);
    return at_x > lh_math_neg(lh_os_system_posix_window_get_width(self)) &&
                   at_y > lh_math_neg(lh_os_system_posix_window_get_height(self)) &&
                   at_x < x->XDisplayWidth(lh_os_system_posix_display, lh_os_system_posix_screen) &&
                   at_y < x->XDisplayHeight(lh_os_system_posix_display, lh_os_system_posix_screen)
               ? lh_bool_true
               : lh_bool_false;
}

/** Wait until the window is on the screen and where it is going to stay, or until
   a second has gone. Windows creates and places a window before CreateWindow
   returns; X maps it when the server gets round to it and the window manager
   places it after that -- some (Weston, under WSLg) map it far off the screen
   first and move it a few hundred milliseconds later. A caller that asks where its
   window is straight after opening it should get the answer, not the parking spot.

   Only the window's own MapNotify is taken off the queue; everything else stays
   there for the pump. */
lh_void
lh_os_system_posix_window_wait_placed(lh_os_system_posix_window_t *self)
{
    const lh_u64_t until =
        lh_os_tick_us() + lh_cast_static(lh_u64_t, LH_OS_SYSTEM_POSIX_WINDOW_MAP_WAIT_MS) * 1000U;
    lh_bool_t mapped = lh_bool_false;
    struct pollfd watch;

    watch.fd = lh_os_system_posix_x->XConnectionNumber(lh_os_system_posix_display);
    watch.events = POLLIN;
    lh_os_system_posix_xevent_t event;
    for (;;)
    {
        const lh_u64_t now = lh_os_tick_us();

        if (!mapped && lh_os_system_posix_x->XCheckTypedWindowEvent(
                           lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
                           LH_OS_SYSTEM_POSIX_X_MAP_NOTIFY, lh_addr_of(event)))
        {
            mapped = lh_bool_true;
        }
        lh_return_if(mapped && lh_os_system_posix_window_is_placed(self));
        lh_return_if(now >= until);
        /* Asked again every few milliseconds once mapped: the move that places it is
           the window manager's, and it does not always tell the window. */
        watch.revents = 0;
        LH_ATTRIBUTE_UNUSED(poll(lh_addr_of(watch), 1,
                                 mapped ? 5 : lh_cast_static(int, ((until - now) / 1000U)) + 1));
    }
}

/** End what only a translucent window has. */
lh_void
lh_os_system_posix_window_free_translucent(lh_os_system_posix_window_t *self)
{
    if (lh_null_ne(self->gc))
    {
        LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XFreeGC(lh_os_system_posix_display, self->gc));
        self->gc = lh_null;
    }
    if (self->colormap != LH_OS_SYSTEM_POSIX_X_NONE)
    {
        LH_ATTRIBUTE_UNUSED(
            lh_os_system_posix_x->XFreeColormap(lh_os_system_posix_display, self->colormap));
        self->colormap = LH_OS_SYSTEM_POSIX_X_NONE;
    }
    lh_runtime_allocator_free(self->shape);
    self->shape = lh_null;
    self->shape_count = 0U;
}

/** Give a translucent window the shape of @p surface: where that is transparent there is
   no window, and a press goes to what is behind. Asked of the server only when the shape
   is not the one it has. */
lh_void
lh_os_system_posix_window_reshape(lh_os_system_posix_window_t *self,
                                  const lh_os_window_surface_t *surface)
{
    const lh_os_system_posix_xext_t *ext = lh_os_system_posix_get_shape_ext();
    const lh_usize_t count = lh_os_system_posix_shape_rows(lh_null, 0U, surface);

    lh_return_if(lh_null_eq(ext) || count == 0U || count > LH_OS_SYSTEM_POSIX_SHAPE_MAX);
    const lh_usize_t size = count * sizeof(lh_ptr_deref(self->shape));
    lh_os_system_posix_xrectangle_t *shape =
        lh_ptr_rcast(lh_os_system_posix_xrectangle_t, lh_runtime_allocator_try_alloc(size));

    lh_return_if(lh_null_eq(shape));
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_shape_rows(shape, count, surface));
    if (count == self->shape_count && lh_memory_is_equal(shape, self->shape, size))
    {
        lh_runtime_allocator_free(shape);
        return;
    }
    lh_runtime_allocator_free(self->shape);
    self->shape = shape;
    self->shape_count = count;
    ext->XShapeCombineRectangles(
        lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
        LH_OS_SYSTEM_POSIX_X_SHAPE_BOUNDING, 0, 0, shape, lh_cast_static(int, count),
        LH_OS_SYSTEM_POSIX_X_SHAPE_SET, LH_OS_SYSTEM_POSIX_X_SHAPE_UNSORTED);
}

lh_os_system_window_handle_t
lh_os_system_window_open(const lh_char_t *title, int width, int height, lh_ptr user,
                         lh_os_system_window_handle_t owner, lh_os_window_frame_t frame, int corner,
                         lh_bool_t translucent, lh_os_window_placement_t placement)
{
    const lh_os_system_posix_x11_t *x;
    lh_os_system_posix_window_t *self;
    lh_os_system_posix_window_t *owner_window;
    unsigned long mask = LH_OS_SYSTEM_POSIX_X_CW_BACK_PIXMAP | LH_OS_SYSTEM_POSIX_X_CW_BIT_GRAVITY |
                         LH_OS_SYSTEM_POSIX_X_CW_EVENT_MASK;
    unsigned int got_width = 0U;
    unsigned int got_height = 0U;
    unsigned int border = 0U;
    unsigned int depth = 0U;
    int at_x = 0;
    int at_y = 0;
    lh_usize_t title_length = 0U;

    lh_assert_runtime_ref(title);
    lh_return_if(width <= 0 || height <= 0, LH_OS_SYSTEM_WINDOW_HANDLE_INVALID);
    lh_return_if(!lh_os_system_posix_connect(), LH_OS_SYSTEM_WINDOW_HANDLE_INVALID);
    x = lh_os_system_posix_x;
    owner_window = lh_os_system_posix_window_find(owner);

    self = lh_ptr_rcast(lh_os_system_posix_window_t, lh_os_alloc(sizeof(lh_ptr_deref(self))));
    lh_return_if(lh_null_eq(self), LH_OS_SYSTEM_WINDOW_HANDLE_INVALID);
    lh_memory_set(self, sizeof(lh_ptr_deref(self)), 0);
    lh_os_system_posix_window_set_user(self, lh_ptr_rcast(lh_os_window_t, user));
    lh_os_system_posix_window_set_owner(self, owner_window);
    lh_os_system_posix_window_set_width(self, width);
    lh_os_system_posix_window_set_height(self, height);
    lh_os_system_posix_window_set_enabled(self, lh_bool_true);
    lh_os_system_posix_window_set_corner(self, corner > 0 ? corner : 0);

    if (placement == lh_os_window_placement_center)
    {
        int area_x;
        int area_y;
        int area_width;
        int area_height;

        /* The middle of what the desktop leaves usable, and the top-left corner
           kept inside it, so that a window bigger than the screen still has its
           title where it can be grabbed -- the Windows backend's two rules. */
        lh_os_system_posix_workarea(lh_addr_of(area_x), lh_addr_of(area_y), lh_addr_of(area_width),
                                    lh_addr_of(area_height));
        at_x = area_x + (area_width - width) / 2;
        at_y = area_y + (area_height - height) / 2;
        at_x = at_x > area_x ? at_x : area_x;
        at_y = at_y > area_y ? at_y : area_y;
    }

    lh_os_system_posix_xset_window_attributes_t attributes;
    lh_memory_set(lh_addr_of(attributes), sizeof(attributes), 0);
    attributes.background_pixmap = LH_OS_SYSTEM_POSIX_X_NONE;
    attributes.bit_gravity = LH_OS_SYSTEM_POSIX_X_NORTH_WEST_GRAVITY;
    attributes.event_mask =
        LH_OS_SYSTEM_POSIX_X_KEY_PRESS_MASK | LH_OS_SYSTEM_POSIX_X_KEY_RELEASE_MASK |
        LH_OS_SYSTEM_POSIX_X_BUTTON_PRESS_MASK | LH_OS_SYSTEM_POSIX_X_BUTTON_RELEASE_MASK |
        LH_OS_SYSTEM_POSIX_X_POINTER_MOTION_MASK | LH_OS_SYSTEM_POSIX_X_STRUCTURE_NOTIFY_MASK |
        LH_OS_SYSTEM_POSIX_X_PROPERTY_CHANGE_MASK | LH_OS_SYSTEM_POSIX_X_FOCUS_CHANGE_MASK |
        LH_OS_SYSTEM_POSIX_X_ENTER_WINDOW_MASK | LH_OS_SYSTEM_POSIX_X_LEAVE_WINDOW_MASK;

    lh_os_system_posix_visual_t *visual = lh_null;

    self->depth = LH_OS_SYSTEM_POSIX_X_COPY_FROM_PARENT;
    self->translucent =
        translucent && frame == lh_os_window_frame_own ? lh_bool_true : lh_bool_false;
    if (self->translucent)
    {
        lh_os_system_posix_xvisual_info_t info;

        /* A visual with room for alpha, which a compositor mixes. Without one the window
           still has the shape of its pixels, and is opaque inside it. A visual that is
           not the parent's needs a colormap and a border of its own. */
        if (x->XMatchVisualInfo(lh_os_system_posix_display, lh_os_system_posix_screen, 32,
                                LH_OS_SYSTEM_POSIX_X_TRUE_COLOR, lh_addr_of(info)) != 0)
        {
            visual = info.visual;
            self->depth = info.depth;
            self->colormap = x->XCreateColormap(lh_os_system_posix_display, lh_os_system_posix_root,
                                                visual, LH_OS_SYSTEM_POSIX_X_ALLOC_NONE);
            attributes.colormap = self->colormap;
            attributes.border_pixel = 0UL;
            mask |= LH_OS_SYSTEM_POSIX_X_CW_COLORMAP | LH_OS_SYSTEM_POSIX_X_CW_BORDER_PIXEL;
        }
    }
    lh_os_system_posix_window_set_window(
        self,
        x->XCreateWindow(lh_os_system_posix_display, lh_os_system_posix_root, at_x, at_y,
                         lh_cast_static(unsigned int, width), lh_cast_static(unsigned int, height),
                         0U, self->depth, LH_OS_SYSTEM_POSIX_X_INPUT_OUTPUT, visual, mask,
                         lh_addr_of(attributes)));
    if (lh_os_system_posix_window_get_window(self) == LH_OS_SYSTEM_POSIX_X_NONE)
    {
        lh_os_system_posix_window_free_translucent(self);
        lh_runtime_allocator_free(self);
        return LH_OS_SYSTEM_WINDOW_HANDLE_INVALID;
    }
    if (lh_null_ne(visual))
    {
        /* The screen's own drawing context is for its own depth. */
        self->gc = x->XCreateGC(lh_os_system_posix_display,
                                lh_os_system_posix_window_get_window(self), 0UL, lh_null);
    }
    /* The title twice: WM_NAME for the window managers that read only that, and
       _NET_WM_NAME in UTF-8 for every current one -- WM_NAME is Latin-1, and a
       Russian title in it is not a Russian title. */
    while (title[title_length] != lh_char_map_nul)
    {
        ++title_length;
    }
    LH_ATTRIBUTE_UNUSED(x->XStoreName(lh_os_system_posix_display,
                                      lh_os_system_posix_window_get_window(self), title));
    LH_ATTRIBUTE_UNUSED(x->XChangeProperty(
        lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
        lh_os_system_posix_atom_net_wm_name, lh_os_system_posix_atom_utf8_string, 8,
        LH_OS_SYSTEM_POSIX_X_PROP_MODE_REPLACE, lh_ptr_rcast(const lh_byte_t, title),
        lh_cast_static(int, title_length)));

    /* The close button sends a message instead of killing the connection. */
    lh_os_system_posix_xid_t protocols[1];

    protocols[0] = lh_os_system_posix_atom_wm_delete_window;
    LH_ATTRIBUTE_UNUSED(x->XSetWMProtocols(
        lh_os_system_posix_display, lh_os_system_posix_window_get_window(self), protocols, 1));

    if (placement == lh_os_window_placement_center)
    {
        /* Without this the window manager places the window itself and the
           position given to XCreateWindow is ignored. */
        lh_os_system_posix_xsize_hints_t hints;

        lh_memory_set(lh_addr_of(hints), sizeof(hints), 0);
        hints.flags = LH_OS_SYSTEM_POSIX_X_US_POSITION | LH_OS_SYSTEM_POSIX_X_P_POSITION;
        hints.x = at_x;
        hints.y = at_y;
        hints.width = width;
        hints.height = height;
        x->XSetWMNormalHints(lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
                             lh_addr_of(hints));
    }
    if (lh_null_ne(owner_window))
    {
        LH_ATTRIBUTE_UNUSED(x->XSetTransientForHint(
            lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
            lh_os_system_posix_window_get_window(owner_window)));
    }
    if (frame == lh_os_window_frame_own)
    {
        /* Motif's hints are the ones every window manager reads to leave the frame
           off: flags = decorations, decorations = none. */
        const long motif[5] = {2L, 0L, 0L, 0L, 0L};

        LH_ATTRIBUTE_UNUSED(x->XChangeProperty(
            lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
            lh_os_system_posix_atom_motif_wm_hints, lh_os_system_posix_atom_motif_wm_hints, 32,
            LH_OS_SYSTEM_POSIX_X_PROP_MODE_REPLACE, lh_ptr_rcast(const lh_byte_t, motif), 5));
    }

    /* Listed before it is mapped: the events of its first moments are for it. And
       the portable window knows its handle before any callback reaches it, as it
       does on Windows from WM_NCCREATE. */
    lh_os_system_posix_window_set_next(self, lh_os_system_posix_windows);
    lh_os_system_posix_windows = self;
    if (lh_null_ne(lh_os_system_posix_window_get_user(self)))
    {
        lh_os_window_set_native(lh_os_system_posix_window_get_user(self), self);
    }
    LH_ATTRIBUTE_UNUSED(
        x->XMapWindow(lh_os_system_posix_display, lh_os_system_posix_window_get_window(self)));
    LH_ATTRIBUTE_UNUSED(x->XFlush(lh_os_system_posix_display));
    lh_os_system_posix_window_wait_placed(self);

    /* The size it was given, which the window manager may not have honoured. */
    lh_os_system_posix_xid_t root;

    if (x->XGetGeometry(lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
                        lh_addr_of(root), lh_addr_of(at_x), lh_addr_of(at_y), lh_addr_of(got_width),
                        lh_addr_of(got_height), lh_addr_of(border), lh_addr_of(depth)) != 0 &&
        got_width > 0U && got_height > 0U)
    {
        lh_os_system_posix_window_set_width(self, lh_cast_static(int, got_width));
        lh_os_system_posix_window_set_height(self, lh_cast_static(int, got_height));
    }
    lh_os_system_posix_window_cut(self);
    if (lh_null_ne(lh_os_system_posix_window_get_user(self)))
    {
        lh_os_window_on_native_resize(lh_os_system_posix_window_get_user(self),
                                      lh_os_system_posix_window_get_width(self),
                                      lh_os_system_posix_window_get_height(self), lh_bool_false);
    }
    LH_ATTRIBUTE_UNUSED(x->XFlush(lh_os_system_posix_display));
    return self;
}

lh_void
lh_os_system_window_set_corner_radius(lh_os_system_window_handle_t handle, int radius)
{
    lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(handle);

    lh_return_if(lh_null_eq(self));
    lh_os_system_posix_window_set_corner(self, radius > 0 ? radius : 0);
    lh_os_system_posix_window_cut(self);
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XFlush(lh_os_system_posix_display));
}

lh_void
lh_os_system_window_minimize(lh_os_system_window_handle_t handle)
{
    lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(handle);

    lh_return_if(lh_null_eq(self));
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XIconifyWindow(
        lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
        lh_os_system_posix_screen));
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XFlush(lh_os_system_posix_display));
}

lh_void
lh_os_system_window_set_maximized(lh_os_system_window_handle_t handle, lh_bool_t maximized)
{
    lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(handle);

    lh_return_if(lh_null_eq(self));
    /* Asked of the window manager, which owns the window's state: the answer comes
       back as a change of _NET_WM_STATE and is reported from there. */
    const long data[5] = {maximized ? 1L : 0L, /* _NET_WM_STATE_ADD / _REMOVE */
                          lh_cast_static(long, lh_os_system_posix_atom_net_wm_state_max_vert),
                          lh_cast_static(long, lh_os_system_posix_atom_net_wm_state_max_horz), 1L,
                          0L};

    lh_os_system_posix_window_request(self, lh_os_system_posix_atom_net_wm_state, data);
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XFlush(lh_os_system_posix_display));
}

lh_bool_t
lh_os_system_window_is_valid(lh_os_system_window_handle_t handle)
{
    return lh_null_ne(handle) ? lh_bool_true : lh_bool_false;
}

lh_void
lh_os_system_window_set_enabled(lh_os_system_window_handle_t handle, lh_bool_t enabled)
{
    lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(handle);

    lh_return_if(lh_null_eq(self));
    lh_os_system_posix_window_set_enabled(self, enabled);
}

lh_void
lh_os_system_window_close(lh_os_system_window_handle_t handle)
{
    lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(handle);
    lh_os_system_posix_window_t *owned;
    lh_os_window_t *user;

    lh_return_if(lh_null_eq(self));
    /* The windows it owns go first, as Windows destroys owned windows before their
       owner: a modal child must not outlive the window it is modal to. */
    for (;;)
    {
        for (owned = lh_os_system_posix_windows; lh_null_ne(owned);
             owned = lh_os_system_posix_window_get_next(owned))
        {
            if (lh_os_system_posix_window_get_owner(owned) == self)
            {
                break;
            }
        }
        if (lh_null_eq(owned))
        {
            break;
        }
        lh_os_system_window_close(owned);
    }
    lh_os_system_posix_window_unlist(self);
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XDestroyWindow(
        lh_os_system_posix_display, lh_os_system_posix_window_get_window(self)));
    lh_os_system_posix_window_free_translucent(self);
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XFlush(lh_os_system_posix_display));
    /* Destroying is synchronous on Windows and ends in WM_DESTROY; the portable
       layer is told here, the same way and at the same point. */
    user = lh_os_system_posix_window_get_user(self);
    if (lh_null_ne(self->blit_buffer))
    {
        lh_runtime_allocator_free(self->blit_buffer);
    }
    lh_runtime_allocator_free(self);
    if (lh_null_ne(user) && lh_os_window_get_native(user) == handle)
    {
        lh_os_window_on_native_destroy(user);
    }
}

/* -- Input ----------------------------------------------------------------- */

/** A wheel notch as a wheel event; false, and nothing sent, for any other button. */
lh_bool_t
lh_os_system_posix_window_send_wheel(lh_os_system_posix_window_t *self,
                                     const lh_os_system_posix_xevent_t *event)
{
    {
        lh_s32_t dx;
        lh_s32_t dy;
        lh_input_event_t input;

        lh_return_if(!lh_os_system_posix_input_wheel_of(event->button.button, lh_addr_of(dx),
                                                        lh_addr_of(dy)),
                     lh_bool_false);
        lh_input_event_init_wheel(lh_addr_of(input), lh_input_coord_from_int(event->button.x),
                                  lh_input_coord_from_int(event->button.y), dx, dy,
                                  lh_os_tick_ms());
        lh_input_event_set_buttons(
            lh_addr_of(input),
            lh_os_system_posix_input_buttons_held(
                event->button.state,
                lh_os_window_get_pressed_buttons(lh_os_system_posix_window_get_user(self))));
        lh_input_event_set_mods(lh_addr_of(input),
                                lh_os_system_posix_input_mods_of(event->button.state));
        lh_os_window_on_native_input(lh_os_system_posix_window_get_user(self), lh_addr_of(input));
    }
    return lh_bool_true;
}

/** A button going @p down or up. X's `state` is what was held *before* the event, so
   the button itself is added or taken away to say what is held after it. */
lh_void
lh_os_system_posix_window_send_button(lh_os_system_posix_window_t *self,
                                      const lh_os_system_posix_xevent_t *event, lh_bool_t down)
{
    const lh_input_button_t button = lh_os_system_posix_input_button_of(event->button.button);
    const lh_u32_t mask = lh_input_button_to_mask(button);
    const lh_u32_t held = lh_os_system_posix_input_buttons_held(
        event->button.state,
        lh_os_window_get_pressed_buttons(lh_os_system_posix_window_get_user(self)));

    lh_input_event_t input;
    lh_input_event_init_pointer(
        lh_addr_of(input), down ? lh_input_kind_pointer_down : lh_input_kind_pointer_up,
        lh_input_device_kind_mouse, 0U, button, lh_input_coord_from_int(event->button.x),
        lh_input_coord_from_int(event->button.y), lh_os_tick_ms());
    lh_input_event_set_buttons(lh_addr_of(input), down ? held | mask : held & ~mask);
    lh_input_event_set_mods(lh_addr_of(input),
                            lh_os_system_posix_input_mods_of(event->button.state));
    lh_os_window_on_native_input(lh_os_system_posix_window_get_user(self), lh_addr_of(input));
}

/** A key going down or up, and the text a press types. The keycode goes along as the
   scancode, so a key ::lh_key_t has no name for can still be told apart. */
lh_void
lh_os_system_posix_window_send_key(lh_os_system_posix_window_t *self,
                                   lh_os_system_posix_xevent_t *event)
{
    lh_os_system_posix_xid_t keysym = LH_OS_SYSTEM_POSIX_X_NONE;
    const lh_u32_t keycode = lh_type_cast(lh_u32_t, event->key.keycode);
    const lh_input_mods_t mods = lh_os_system_posix_input_mods_of(event->key.state);
    const lh_bool_t pressed =
        event->type == LH_OS_SYSTEM_POSIX_X_KEY_PRESS ? lh_bool_true : lh_bool_false;
    lh_bool_t repeat = lh_bool_false;

    if (!pressed && lh_os_system_posix_is_repeat(event))
    {
        lh_os_system_posix_repeat_keycode = keycode;
        return;
    }
    if (pressed)
    {
        repeat = lh_type_cast(lh_bool_t, lh_os_system_posix_repeat_keycode == keycode);
    }
    lh_os_system_posix_repeat_keycode = 0U;
    /* The keysym with the layout and Shift applied: what the key means now. */
    char text[8];
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XLookupString(lh_addr_of(event->key), text,
                                                            lh_type_cast(int, sizeof(text)),
                                                            lh_addr_of(keysym), lh_null));
    lh_input_event_t input;

    lh_input_event_init_key(lh_addr_of(input), lh_os_system_posix_key_from_keysym(keysym), pressed,
                            repeat, keycode, lh_os_tick_ms());
    lh_input_event_set_mods(lh_addr_of(input), mods);
    lh_os_window_on_native_input(lh_os_system_posix_window_get_user(self), lh_addr_of(input));
    /* Text only from a press, and not from a chord: Ctrl+C is a command, and Windows
       sends no WM_CHAR for Alt+key either. The window may have gone in the sink, so
       it is looked up again. */
    if (pressed &&
        (event->key.state & (LH_OS_SYSTEM_POSIX_X_CONTROL_MASK | LH_OS_SYSTEM_POSIX_X_MOD1_MASK)) ==
            0U &&
        lh_null_ne(lh_os_system_posix_window_find_xid(event->any.window)))
    {
        const lh_u32_t code = lh_os_system_posix_text_from_keysym(keysym);

        if (code != 0U)
        {
            lh_input_event_init_text(lh_addr_of(input), code, lh_os_tick_ms());
            lh_input_event_set_mods(lh_addr_of(input), mods);
            lh_os_window_on_native_input(lh_os_system_posix_window_get_user(self),
                                         lh_addr_of(input));
        }
    }
}

/** Hand one X event to the window it is for. */
lh_void
lh_os_system_posix_dispatch(lh_os_system_posix_xevent_t *event)
{
    lh_os_system_posix_window_t *self = lh_os_system_posix_window_find_xid(event->any.window);

    lh_return_if(lh_null_eq(self));
    switch (event->type)
    {
    case LH_OS_SYSTEM_POSIX_X_CONFIGURE_NOTIFY:
        if (event->configure.configured == lh_os_system_posix_window_get_window(self) &&
            (event->configure.width != lh_os_system_posix_window_get_width(self) ||
             event->configure.height != lh_os_system_posix_window_get_height(self)))
        {
            lh_os_system_posix_window_set_width(self, event->configure.width);
            lh_os_system_posix_window_set_height(self, event->configure.height);
            lh_os_system_posix_window_cut(self);
            lh_os_window_on_native_resize(lh_os_system_posix_window_get_user(self),
                                          lh_os_system_posix_window_get_width(self),
                                          lh_os_system_posix_window_get_height(self),
                                          lh_os_system_posix_window_is_maximized(self));
        }
        return;
    case LH_OS_SYSTEM_POSIX_X_PROPERTY_NOTIFY:
        if (event->property.atom == lh_os_system_posix_atom_net_wm_state)
        {
            const lh_bool_t maximized = lh_os_system_posix_window_read_maximized(self);

            if (maximized != lh_os_system_posix_window_is_maximized(self))
            {
                lh_os_system_posix_window_set_maximized(self, maximized);
                lh_os_system_posix_window_cut(self);
                lh_os_window_on_native_resize(lh_os_system_posix_window_get_user(self),
                                              lh_os_system_posix_window_get_width(self),
                                              lh_os_system_posix_window_get_height(self),
                                              maximized);
            }
        }
        return;
    case LH_OS_SYSTEM_POSIX_X_CLIENT_MESSAGE:
        if (event->client.message_type == lh_os_system_posix_atom_wm_protocols &&
            lh_cast_static(lh_os_system_posix_xid_t, event->client.data[0]) ==
                lh_os_system_posix_atom_wm_delete_window)
        {
            /* The close button of the window manager's frame. On Windows this is
               WM_CLOSE, which destroys the window unless the application says no --
               and the portable layer learns about it the same way, from the destroy. */
            if (lh_os_window_can_close(lh_os_system_posix_window_get_user(self)))
            {
                lh_os_system_window_close(self);
            }
        }
        return;
    default:
        break;
    }

    /* Input. A window disabled for a modal child of its own gets none, as a
       disabled window on Windows gets none. */
    lh_return_if(!lh_os_system_posix_window_is_enabled(self));
    switch (event->type)
    {
    case LH_OS_SYSTEM_POSIX_X_BUTTON_PRESS:
        if (lh_os_system_posix_window_send_wheel(self, event))
        {
            return;
        }
        if (event->button.button == LH_OS_SYSTEM_POSIX_X_BUTTON_LEFT &&
            lh_os_system_posix_window_begin_moveresize(
                self,
                lh_os_window_zone_at(lh_os_system_posix_window_get_user(self), event->button.x,
                                     event->button.y),
                event->button.x_root, event->button.y_root))
        {
            return;
        }
        lh_os_system_posix_window_send_button(self, event, lh_bool_true);
        return;
    case LH_OS_SYSTEM_POSIX_X_BUTTON_RELEASE:
        /* The wheel's release half says nothing a press did not. */
        if (lh_os_system_posix_input_button_of(event->button.button) != lh_input_button_none)
        {
            lh_os_system_posix_window_send_button(self, event, lh_bool_false);
        }
        return;
    case LH_OS_SYSTEM_POSIX_X_MOTION_NOTIFY:
    {
        lh_input_event_t input;

        lh_input_event_init_pointer(lh_addr_of(input), lh_input_kind_pointer_move,
                                    lh_input_device_kind_mouse, 0U, lh_input_button_none,
                                    lh_input_coord_from_int(event->motion.x),
                                    lh_input_coord_from_int(event->motion.y), lh_os_tick_ms());
        lh_input_event_set_buttons(
            lh_addr_of(input),
            lh_os_system_posix_input_buttons_held(
                event->motion.state,
                lh_os_window_get_pressed_buttons(lh_os_system_posix_window_get_user(self))));
        lh_input_event_set_mods(lh_addr_of(input),
                                lh_os_system_posix_input_mods_of(event->motion.state));
        lh_os_window_on_native_input(lh_os_system_posix_window_get_user(self), lh_addr_of(input));
        return;
    }
    case LH_OS_SYSTEM_POSIX_X_ENTER_NOTIFY:
    case LH_OS_SYSTEM_POSIX_X_LEAVE_NOTIFY:
    {
        lh_input_event_t input;

        /* A grab, a press among them, says the same without the pointer going anywhere. */
        lh_return_if(event->crossing.mode != LH_OS_SYSTEM_POSIX_X_NOTIFY_NORMAL);
        lh_input_event_init_pointer(lh_addr_of(input),
                                    event->type == LH_OS_SYSTEM_POSIX_X_ENTER_NOTIFY
                                        ? lh_input_kind_pointer_enter
                                        : lh_input_kind_pointer_leave,
                                    lh_input_device_kind_mouse, 0U, lh_input_button_none,
                                    lh_input_coord_from_int(event->crossing.x),
                                    lh_input_coord_from_int(event->crossing.y), lh_os_tick_ms());
        lh_input_event_set_buttons(
            lh_addr_of(input),
            lh_os_system_posix_input_buttons_held(
                event->crossing.state,
                lh_os_window_get_pressed_buttons(lh_os_system_posix_window_get_user(self))));
        lh_input_event_set_mods(lh_addr_of(input),
                                lh_os_system_posix_input_mods_of(event->crossing.state));
        lh_os_window_on_native_input(lh_os_system_posix_window_get_user(self), lh_addr_of(input));
        return;
    }
    case LH_OS_SYSTEM_POSIX_X_KEY_PRESS:
    case LH_OS_SYSTEM_POSIX_X_KEY_RELEASE:
        lh_os_system_posix_window_send_key(self, event);
        return;
    case LH_OS_SYSTEM_POSIX_X_FOCUS_IN:
    case LH_OS_SYSTEM_POSIX_X_FOCUS_OUT:
    {
        lh_input_event_t input;

        /* A grab moves the focus for a moment without the window losing it, and a
           pointer detail is about the window under the mouse, not this one. */
        lh_return_if(event->focus.mode == LH_OS_SYSTEM_POSIX_X_NOTIFY_GRAB ||
                     event->focus.mode == LH_OS_SYSTEM_POSIX_X_NOTIFY_UNGRAB ||
                     event->focus.detail == LH_OS_SYSTEM_POSIX_X_NOTIFY_POINTER);
        lh_input_event_init(lh_addr_of(input),
                            event->type == LH_OS_SYSTEM_POSIX_X_FOCUS_IN ? lh_input_kind_focus_in
                                                                         : lh_input_kind_focus_out,
                            lh_input_device_kind_keyboard, lh_os_tick_ms());
        lh_os_window_on_native_input(lh_os_system_posix_window_get_user(self), lh_addr_of(input));
        return;
    }
    default:
        return;
    }
}

/** The first window whose tick is due at @p now, or ::lh_null. Asked afresh after
   every callback, because a callback can close any window, its own included, and a
   list walked across that is a list of freed memory. */
lh_os_system_posix_window_t *
lh_os_system_posix_first_due(lh_u64_t now)
{
    lh_os_system_posix_window_t *window;

    for (window = lh_os_system_posix_windows; lh_null_ne(window);
         window = lh_os_system_posix_window_get_next(window))
    {
        lh_return_if(lh_os_system_posix_window_get_tick_ms(window) != 0U &&
                         lh_os_system_posix_window_get_tick_due_us(window) <= now,
                     window);
    }
    return lh_null;
}

/** Milliseconds until the earliest tick, or -1 for none. */
int
lh_os_system_posix_until_tick(lh_u64_t now)
{
    const lh_os_system_posix_window_t *window;
    lh_u64_t soonest = 0U;
    lh_bool_t any = lh_bool_false;

    for (window = lh_os_system_posix_windows; lh_null_ne(window);
         window = lh_os_system_posix_window_get_next(window))
    {
        if (lh_os_system_posix_window_get_tick_ms(window) != 0U &&
            (!any || lh_os_system_posix_window_get_tick_due_us(window) < soonest))
        {
            soonest = lh_os_system_posix_window_get_tick_due_us(window);
            any = lh_bool_true;
        }
    }
    lh_return_if(!any, -1);
    lh_return_if(soonest <= now, 0);
    /* Rounded up: waking a millisecond early only to find nothing due is a spin. */
    return (int)((soonest - now + 999U) / 1000U);
}

lh_os_system_window_pump_result_t
lh_os_system_window_pump_wait(lh_tick_t timeout_ms)
{
    const lh_os_system_posix_x11_t *x = lh_os_system_posix_x;
    lh_bool_t handled = lh_bool_false;
    lh_os_system_posix_window_t *window;

    if (lh_os_system_posix_quit)
    {
        lh_os_system_posix_quit = lh_bool_false;
        return lh_os_system_window_pump_quit;
    }
    int wait = timeout_ms == LH_TICK_T_MAX ? -1 : lh_cast_static(int, timeout_ms);

    if (lh_null_eq(lh_os_system_posix_display))
    {
        /* Nothing to wait on but the time. */
        LH_ATTRIBUTE_UNUSED(poll(lh_null, 0, wait));
        return lh_os_system_window_pump_timeout;
    }

    lh_u64_t now = lh_os_tick_us();
    int tick = lh_os_system_posix_until_tick(now);

    if (tick >= 0 && (wait < 0 || tick < wait))
    {
        wait = tick;
    }
    /* XPending also sends what is buffered, so a request made in the last pass is
       on its way before this waits. Something already queued is no time to sleep. */
    if (x->XPending(lh_os_system_posix_display) > 0)
    {
        wait = 0;
    }
    if (wait != 0)
    {
        struct pollfd watch;

        watch.fd = x->XConnectionNumber(lh_os_system_posix_display);
        watch.events = POLLIN;
        watch.revents = 0;
        LH_ATTRIBUTE_UNUSED(poll(lh_addr_of(watch), 1, wait));
    }

    while (x->XPending(lh_os_system_posix_display) > 0)
    {
        lh_os_system_posix_xevent_t event;

        LH_ATTRIBUTE_UNUSED(x->XNextEvent(lh_os_system_posix_display, lh_addr_of(event)));
        lh_os_system_posix_dispatch(lh_addr_of(event));
        handled = lh_bool_true;
    }

    now = lh_os_tick_us();
    for (window = lh_os_system_posix_first_due(now); lh_null_ne(window);
         window = lh_os_system_posix_first_due(now))
    {
        /* From now, not from when it was due: a tick that is late does not come
           back twice to catch up, which a busy UI would only fall further behind on. */
        lh_os_system_posix_window_set_tick_due_us(
            window,
            now + lh_cast_static(lh_u64_t, lh_os_system_posix_window_get_tick_ms(window)) * 1000U);
        lh_os_window_on_native_tick(lh_os_system_posix_window_get_user(window));
        handled = lh_bool_true;
    }
    LH_ATTRIBUTE_UNUSED(x->XFlush(lh_os_system_posix_display));

    if (lh_os_system_posix_quit)
    {
        lh_os_system_posix_quit = lh_bool_false;
        return lh_os_system_window_pump_quit;
    }
    return handled ? lh_os_system_window_pump_message : lh_os_system_window_pump_timeout;
}

lh_void
lh_os_system_window_post_quit(void)
{
    /* Read by the pump on its way out, or at the start of the next one: the quit is
       always posted from inside a callback the pump is running, on its thread. */
    lh_os_system_posix_quit = lh_bool_true;
}

lh_void
lh_os_system_window_set_timer(lh_os_system_window_handle_t handle, lh_u32_t ms)
{
    lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(handle);

    lh_return_if(lh_null_eq(self));
    lh_os_system_posix_window_set_tick_ms(self, ms);
    lh_os_system_posix_window_set_tick_due_us(self, lh_os_tick_us() +
                                                        lh_cast_static(lh_u64_t, ms) * 1000U);
}

lh_bool_t
lh_os_system_window_get_client_size(lh_os_system_window_handle_t handle, int *width, int *height)
{
    const lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(handle);

    lh_return_if(lh_null_eq(self) || lh_null_eq(width) || lh_null_eq(height), lh_bool_false);
    lh_ptr_deref(width) = lh_os_system_posix_window_get_width(self);
    lh_ptr_deref(height) = lh_os_system_posix_window_get_height(self);
    return lh_bool_true;
}

lh_bool_t
lh_os_system_window_get_position(lh_os_system_window_handle_t handle, int *x, int *y)
{
    const lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(handle);
    lh_os_system_posix_xid_t child = LH_OS_SYSTEM_POSIX_X_NONE;

    lh_return_if(lh_null_eq(self) || lh_null_eq(x) || lh_null_eq(y), lh_bool_false);
    /* Where its top-left pixel is on the screen. A window manager's frame puts the
       window inside a window of its own, so the position X keeps is relative to
       that and says nothing about the screen. */
    return lh_os_system_posix_x->XTranslateCoordinates(
               lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
               lh_os_system_posix_root, 0, 0, x, y, lh_addr_of(child)) != 0
               ? lh_bool_true
               : lh_bool_false;
}

lh_bool_t
lh_os_system_posix_window_present(lh_ptr native_handle, const lh_os_window_surface_t *surface,
                                  const lh_math_rect_t *damage)
{
    lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(native_handle);
    lh_return_if(lh_null_eq(self) || lh_null_eq(lh_os_system_posix_x) ||
                     lh_null_eq(lh_os_system_posix_display) || lh_null_eq(surface) ||
                     lh_null_eq(lh_os_window_surface_get_pixels(surface)),
                 lh_bool_false);

    const lh_u32_t surface_width = lh_os_window_surface_get_width(surface);
    const lh_u32_t surface_height = lh_os_window_surface_get_height(surface);
    const lh_usize_t source_stride = lh_os_window_surface_get_stride(surface);
    lh_return_if(surface_width == 0U || surface_height == 0U ||
                     source_stride < lh_cast_static(lh_usize_t, surface_width) * 4U,
                 lh_bool_false);

    int x0 = 0;
    int y0 = 0;
    int x1 = lh_cast_static(int, surface_width);
    int y1 = lh_cast_static(int, surface_height);
    if (damage != lh_null && !lh_math_rect_is_empty(damage))
    {
        const lh_s64_t dx = lh_cast_static(lh_s64_t, lh_math_rect_get_x(damage));
        const lh_s64_t dy = lh_cast_static(lh_s64_t, lh_math_rect_get_y(damage));
        const lh_s64_t dw = lh_cast_static(lh_s64_t, lh_math_rect_get_width(damage));
        const lh_s64_t dh = lh_cast_static(lh_s64_t, lh_math_rect_get_height(damage));
        if (dx > x0)
        {
            x0 = dx > x1 ? x1 : lh_cast_static(int, dx);
        }
        if (dy > y0)
        {
            y0 = dy > y1 ? y1 : lh_cast_static(int, dy);
        }
        if (dx + dw < x1)
        {
            x1 = dx + dw < 0 ? 0 : lh_cast_static(int, dx + dw);
        }
        if (dy + dh < y1)
        {
            y1 = dy + dh < 0 ? 0 : lh_cast_static(int, dy + dh);
        }
        lh_return_if(x0 >= x1 || y0 >= y1, lh_bool_true);
    }

    const lh_u32_t copy_width = lh_cast_static(lh_u32_t, x1 - x0);
    const lh_u32_t copy_height = lh_cast_static(lh_u32_t, y1 - y0);
    const lh_usize_t needed =
        lh_cast_static(lh_usize_t, copy_width) * lh_cast_static(lh_usize_t, copy_height) * 4U;
    if (self->blit_capacity < needed)
    {
        lh_byte_t *next = lh_cast_static(lh_byte_t *, lh_runtime_allocator_alloc(needed));
        lh_return_if(lh_null_eq(next), lh_bool_false);
        if (lh_null_ne(self->blit_buffer))
        {
            lh_runtime_allocator_free(self->blit_buffer);
        }
        self->blit_buffer = next;
        self->blit_capacity = needed;
    }

    const lh_byte_t *src_pixels = lh_os_window_surface_get_pixels(surface);
    for (lh_u32_t row = 0U; row < copy_height; ++row)
    {
        const lh_byte_t *src_row =
            src_pixels + lh_cast_static(lh_usize_t, y0 + lh_cast_static(int, row)) * source_stride +
            lh_cast_static(lh_usize_t, x0) * 4U;
        lh_byte_t *dst_row = self->blit_buffer + lh_cast_static(lh_usize_t, row) * copy_width * 4U;
        for (lh_u32_t col = 0U; col < copy_width; ++col)
        {
            const lh_usize_t off = lh_cast_static(lh_usize_t, col) * 4U;
            const lh_u32_t color = lh_draw_color_from_channels(
                src_row[off + 0U], src_row[off + 1U], src_row[off + 2U], src_row[off + 3U]);
            const lh_u32_t shown = self->translucent ? lh_draw_color_premultiply(color) : color;

            dst_row[off + 0U] = lh_draw_color_get_blue(shown);
            dst_row[off + 1U] = lh_draw_color_get_green(shown);
            dst_row[off + 2U] = lh_draw_color_get_red(shown);
            dst_row[off + 3U] = lh_draw_color_get_alpha(shown);
        }
    }

    lh_os_system_posix_ximage_t image;
    lh_memory_set(lh_addr_of(image), sizeof(image), 0);
    image.width = lh_cast_static(int, copy_width);
    image.height = lh_cast_static(int, copy_height);
    image.format = LH_OS_SYSTEM_POSIX_X_Z_PIXMAP;
    image.data = lh_ptr_rcast(char, self->blit_buffer);
    image.byte_order = LH_OS_SYSTEM_POSIX_X_LSB_FIRST;
    image.bitmap_unit = 32;
    image.bitmap_bit_order = LH_OS_SYSTEM_POSIX_X_LSB_FIRST;
    image.bitmap_pad = 32;
    image.depth = lh_null_ne(self->gc) ? self->depth
                                       : lh_os_system_posix_x->XDefaultDepth(
                                             lh_os_system_posix_display, lh_os_system_posix_screen);
    image.bytes_per_line = lh_cast_static(int, copy_width * 4U);
    image.bits_per_pixel = 32;
    image.red_mask = 0x00FF0000UL;
    image.green_mask = 0x0000FF00UL;
    image.blue_mask = 0x000000FFUL;
    lh_return_if(lh_os_system_posix_x->XInitImage(lh_addr_of(image)) == 0, lh_bool_false);

    void *gc = lh_null_ne(self->gc) ? self->gc
                                    : lh_os_system_posix_x->XDefaultGC(lh_os_system_posix_display,
                                                                       lh_os_system_posix_screen);

    if (self->translucent)
    {
        lh_os_system_posix_window_reshape(self, surface);
    }
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XPutImage(
        lh_os_system_posix_display, lh_os_system_posix_window_get_window(self), gc,
        lh_addr_of(image), 0, 0, x0, y0, copy_width, copy_height));
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XFlush(lh_os_system_posix_display));
    return lh_bool_true;
}

lh_void
lh_os_system_window_set_topmost(lh_os_system_window_handle_t handle, lh_bool_t topmost)
{
    const lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(handle);

    lh_return_if(lh_null_eq(self));
    const long data[5] = {topmost ? 1L : 0L, /* _NET_WM_STATE_ADD / _REMOVE */
                          lh_cast_static(long, lh_os_system_posix_atom_net_wm_state_above), 0L, 1L,
                          0L};

    lh_os_system_posix_window_request(self, lh_os_system_posix_atom_net_wm_state, data);
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XFlush(lh_os_system_posix_display));
}

lh_void
lh_os_system_window_set_icon(lh_os_system_window_handle_t handle,
                             const lh_os_window_surface_t *icon)
{
    const lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(handle);

    lh_return_if(lh_null_eq(self) || !lh_os_window_surface_is_valid(icon));
    const lh_u32_t width = lh_os_window_surface_get_width(icon);
    const lh_u32_t side =
        width < LH_OS_SYSTEM_POSIX_WINDOW_ICON_MAX ? width : LH_OS_SYSTEM_POSIX_WINDOW_ICON_MAX;
    const lh_usize_t count = lh_cast_static(lh_usize_t, side) * side;
    /* A side, a side and the pixels as `0xAARRGGBB`: format 32, which Xlib takes as
       `long`s whatever the width of a long is. The scaled bytes are read out of the end
       of the same buffer the longs fill from its start. */
    unsigned long *data =
        lh_ptr_rcast(unsigned long, lh_runtime_allocator_try_alloc((count + 2U) * sizeof(*data)));

    lh_return_if(lh_null_eq(data));
    lh_byte_t *pixels =
        lh_ptr_rcast(lh_byte_t, data) + (count + 2U) * sizeof(lh_ptr_deref(data)) - count * 4U;
    lh_draw_image_t image;
    lh_draw_target_t target;

    lh_draw_image_init(lh_addr_of(image), lh_os_window_surface_get_pixels(icon), width,
                       lh_os_window_surface_get_height(icon),
                       lh_os_window_surface_get_stride(icon));
    lh_draw_target_init(lh_addr_of(target), pixels, lh_cast_static(int, side),
                        lh_cast_static(int, side), lh_cast_static(lh_usize_t, side) * 4U);
    if (lh_draw_image_try_scale(lh_addr_of(image), lh_addr_of(target)))
    {
        data[0] = side;
        data[1] = side;
        for (lh_usize_t i = 0U; i < count; ++i)
        {
            const lh_u32_t color = lh_draw_color_from_channels(
                pixels[i * 4U], pixels[i * 4U + 1U], pixels[i * 4U + 2U], pixels[i * 4U + 3U]);

            data[i + 2U] = lh_bit_or(
                lh_bit_shl(lh_cast_static(unsigned long, lh_draw_color_get_alpha(color)), 24),
                lh_cast_static(unsigned long, lh_bit_shr(color, 8)));
        }
        LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XChangeProperty(
            lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
            lh_os_system_posix_atom_net_wm_icon, LH_OS_SYSTEM_POSIX_X_XA_CARDINAL, 32,
            LH_OS_SYSTEM_POSIX_X_PROP_MODE_REPLACE, lh_ptr_rcast(const lh_byte_t, data),
            lh_cast_static(int, count + 2U)));
        LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XFlush(lh_os_system_posix_display));
    }
    lh_runtime_allocator_free(data);
}

lh_void
lh_os_system_window_start_move(lh_os_system_window_handle_t handle)
{
    lh_os_system_posix_window_t *self = lh_os_system_posix_window_find(handle);
    lh_os_system_posix_xid_t root = LH_OS_SYSTEM_POSIX_X_NONE;
    lh_os_system_posix_xid_t child = LH_OS_SYSTEM_POSIX_X_NONE;
    int root_x = 0;
    int root_y = 0;
    int x = 0;
    int y = 0;
    unsigned int state = 0U;

    lh_return_if(lh_null_eq(self));
    lh_return_if(lh_os_system_posix_x->XQueryPointer(
                     lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
                     lh_addr_of(root), lh_addr_of(child), lh_addr_of(root_x), lh_addr_of(root_y),
                     lh_addr_of(x), lh_addr_of(y), lh_addr_of(state)) == 0);
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_window_begin_moveresize(self, lh_os_window_zone_caption,
                                                                   root_x, root_y));
    LH_ATTRIBUTE_UNUSED(lh_os_system_posix_x->XFlush(lh_os_system_posix_display));
    /* The window manager has the pointer now, the release among it: the press is over for
       the application, as WM_CAPTURECHANGED says it on Windows. */
    if (lh_os_window_get_pressed_buttons(lh_os_system_posix_window_get_user(self)) != 0U)
    {
        lh_input_event_t input;

        lh_input_event_init_pointer(lh_addr_of(input), lh_input_kind_pointer_cancel,
                                    lh_input_device_kind_mouse, 0U, lh_input_button_none,
                                    lh_input_coord_from_int(x), lh_input_coord_from_int(y),
                                    lh_os_tick_ms());
        lh_os_window_on_native_input(lh_os_system_posix_window_get_user(self), lh_addr_of(input));
    }
}

lh_bool_t
lh_os_system_window_get_work_area(lh_math_rect_t *area)
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    lh_return_if(lh_null_eq(area) || !lh_os_system_posix_connect(), lh_bool_false);
    lh_os_system_posix_workarea(lh_addr_of(x), lh_addr_of(y), lh_addr_of(width),
                                lh_addr_of(height));
    lh_math_rect_init(area, x, y, width, height);
    return lh_bool_true;
}

struct lh_os_system_posix_window *
lh_os_system_posix_window_get_next(const lh_os_system_posix_window_t *self)
{
    lh_assert_runtime_ref(self);
    return self->next;
}

lh_void
lh_os_system_posix_window_set_next(lh_os_system_posix_window_t *self,
                                   struct lh_os_system_posix_window *next)
{
    lh_assert_runtime_ref(self);
    self->next = next;
}

struct lh_os_window *
lh_os_system_posix_window_get_user(const lh_os_system_posix_window_t *self)
{
    lh_assert_runtime_ref(self);
    return self->user;
}

lh_void
lh_os_system_posix_window_set_user(lh_os_system_posix_window_t *self, struct lh_os_window *user)
{
    lh_assert_runtime_ref(self);
    self->user = user;
}

struct lh_os_system_posix_window *
lh_os_system_posix_window_get_owner(const lh_os_system_posix_window_t *self)
{
    lh_assert_runtime_ref(self);
    return self->owner;
}

lh_void
lh_os_system_posix_window_set_owner(lh_os_system_posix_window_t *self,
                                    struct lh_os_system_posix_window *owner)
{
    lh_assert_runtime_ref(self);
    self->owner = owner;
}

lh_os_system_posix_xid_t
lh_os_system_posix_window_get_window(const lh_os_system_posix_window_t *self)
{
    lh_assert_runtime_ref(self);
    return self->window;
}

lh_void
lh_os_system_posix_window_set_window(lh_os_system_posix_window_t *self,
                                     lh_os_system_posix_xid_t window)
{
    lh_assert_runtime_ref(self);
    self->window = window;
}

int
lh_os_system_posix_window_get_width(const lh_os_system_posix_window_t *self)
{
    lh_assert_runtime_ref(self);
    return self->width;
}

lh_void
lh_os_system_posix_window_set_width(lh_os_system_posix_window_t *self, int width)
{
    lh_assert_runtime_ref(self);
    self->width = width;
}

int
lh_os_system_posix_window_get_height(const lh_os_system_posix_window_t *self)
{
    lh_assert_runtime_ref(self);
    return self->height;
}

lh_void
lh_os_system_posix_window_set_height(lh_os_system_posix_window_t *self, int height)
{
    lh_assert_runtime_ref(self);
    self->height = height;
}

int
lh_os_system_posix_window_get_corner(const lh_os_system_posix_window_t *self)
{
    lh_assert_runtime_ref(self);
    return self->corner;
}

lh_void
lh_os_system_posix_window_set_corner(lh_os_system_posix_window_t *self, int corner)
{
    lh_assert_runtime_ref(self);
    self->corner = corner;
}

lh_bool_t
lh_os_system_posix_window_is_enabled(const lh_os_system_posix_window_t *self)
{
    lh_assert_runtime_ref(self);
    return self->enabled;
}

lh_void
lh_os_system_posix_window_set_enabled(lh_os_system_posix_window_t *self, lh_bool_t enabled)
{
    lh_assert_runtime_ref(self);
    self->enabled = enabled;
}

lh_bool_t
lh_os_system_posix_window_is_maximized(const lh_os_system_posix_window_t *self)
{
    lh_assert_runtime_ref(self);
    return self->maximized;
}

lh_void
lh_os_system_posix_window_set_maximized(lh_os_system_posix_window_t *self, lh_bool_t maximized)
{
    lh_assert_runtime_ref(self);
    self->maximized = maximized;
}

lh_u32_t
lh_os_system_posix_window_get_tick_ms(const lh_os_system_posix_window_t *self)
{
    lh_assert_runtime_ref(self);
    return self->tick_ms;
}

lh_void
lh_os_system_posix_window_set_tick_ms(lh_os_system_posix_window_t *self, lh_u32_t tick_ms)
{
    lh_assert_runtime_ref(self);
    self->tick_ms = tick_ms;
}

lh_u64_t
lh_os_system_posix_window_get_tick_due_us(const lh_os_system_posix_window_t *self)
{
    lh_assert_runtime_ref(self);
    return self->tick_due_us;
}

lh_void
lh_os_system_posix_window_set_tick_due_us(lh_os_system_posix_window_t *self, lh_u64_t tick_due_us)
{
    lh_assert_runtime_ref(self);
    self->tick_due_us = tick_due_us;
}

lh_void
lh_os_system_window_set_title(lh_os_system_window_handle_t handle, const lh_char_t *title)
{
    lh_return_if(lh_null_eq(handle) || lh_null_eq(title) || lh_null_eq(lh_os_system_posix_display));
    const lh_os_system_posix_x11_t *x = lh_os_system_posix_x;
    lh_os_system_posix_window_t *self = lh_ptr_rcast(lh_os_system_posix_window_t, handle);
    lh_usize_t title_length = 0U;

    while (title[title_length] != lh_char_map_nul)
    {
        ++title_length;
    }
    LH_ATTRIBUTE_UNUSED(x->XStoreName(lh_os_system_posix_display,
                                      lh_os_system_posix_window_get_window(self), title));
    LH_ATTRIBUTE_UNUSED(x->XChangeProperty(
        lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
        lh_os_system_posix_atom_net_wm_name, lh_os_system_posix_atom_utf8_string, 8,
        LH_OS_SYSTEM_POSIX_X_PROP_MODE_REPLACE, lh_ptr_rcast(const lh_byte_t, title),
        lh_cast_static(int, title_length)));
    LH_ATTRIBUTE_UNUSED(x->XFlush(lh_os_system_posix_display));
}

unsigned int
lh_os_system_posix_cursor_shape(lh_os_window_cursor_t cursor)
{
    switch (cursor)
    {
    case lh_os_window_cursor_text:
        return LH_OS_SYSTEM_POSIX_XC_XTERM;
    case lh_os_window_cursor_pointer:
        return LH_OS_SYSTEM_POSIX_XC_HAND2;
    case lh_os_window_cursor_resize_ns:
        return LH_OS_SYSTEM_POSIX_XC_SB_V_DOUBLE_ARROW;
    case lh_os_window_cursor_resize_ew:
        return LH_OS_SYSTEM_POSIX_XC_SB_H_DOUBLE_ARROW;
    case lh_os_window_cursor_wait:
        return LH_OS_SYSTEM_POSIX_XC_WATCH;
    case lh_os_window_cursor_default:
    default:
        return LH_OS_SYSTEM_POSIX_XC_LEFT_PTR;
    }
}

lh_void
lh_os_system_window_set_cursor(lh_os_system_window_handle_t handle, lh_os_window_cursor_t cursor)
{
    lh_return_if(lh_null_eq(handle) || lh_null_eq(lh_os_system_posix_display));
    const lh_os_system_posix_x11_t *x = lh_os_system_posix_x;
    lh_os_system_posix_window_t *self = lh_ptr_rcast(lh_os_system_posix_window_t, handle);
    lh_os_system_posix_xid_t win = lh_os_system_posix_window_get_window(self);

    if (cursor == lh_os_window_cursor_default)
    {
        LH_ATTRIBUTE_UNUSED(x->XUndefineCursor(lh_os_system_posix_display, win));
    }
    else
    {
        lh_os_system_posix_xid_t xc =
            x->XCreateFontCursor(lh_os_system_posix_display, lh_os_system_posix_cursor_shape(cursor));
        if (xc != 0UL)
        {
            LH_ATTRIBUTE_UNUSED(x->XDefineCursor(lh_os_system_posix_display, win, xc));
            LH_ATTRIBUTE_UNUSED(x->XFreeCursor(lh_os_system_posix_display, xc));
        }
    }
    LH_ATTRIBUTE_UNUSED(x->XFlush(lh_os_system_posix_display));
}

lh_void
lh_os_system_window_set_min_size(lh_os_system_window_handle_t handle, int min_width,
                                 int min_height)
{
    lh_return_if(lh_null_eq(handle) || lh_null_eq(lh_os_system_posix_display));
    const lh_os_system_posix_x11_t *x = lh_os_system_posix_x;
    lh_os_system_posix_window_t *self = lh_ptr_rcast(lh_os_system_posix_window_t, handle);
    lh_os_system_posix_xsize_hints_t hints;

    lh_memory_set(lh_addr_of(hints), sizeof(hints), 0);
    hints.flags = LH_OS_SYSTEM_POSIX_X_P_MIN_SIZE;
    hints.min_width = min_width > 0 ? min_width : 1;
    hints.min_height = min_height > 0 ? min_height : 1;
    x->XSetWMNormalHints(lh_os_system_posix_display, lh_os_system_posix_window_get_window(self),
                         lh_addr_of(hints));
    LH_ATTRIBUTE_UNUSED(x->XFlush(lh_os_system_posix_display));
}

lh_float_t
lh_os_system_window_get_scale(lh_os_system_window_handle_t handle)
{
    LH_ATTRIBUTE_UNUSED(handle);
    return 1.0f;
}

lh_void
lh_os_system_window_invalidate(lh_os_system_window_handle_t handle)
{
    lh_return_if(lh_null_eq(handle) || lh_null_eq(lh_os_system_posix_display));
    const lh_os_system_posix_x11_t *x = lh_os_system_posix_x;
    lh_os_system_posix_window_t *self = lh_ptr_rcast(lh_os_system_posix_window_t, handle);

    LH_ATTRIBUTE_UNUSED(x->XClearArea(lh_os_system_posix_display,
                                      lh_os_system_posix_window_get_window(self), 0, 0, 0U, 0U,
                                      1));
    LH_ATTRIBUTE_UNUSED(x->XFlush(lh_os_system_posix_display));
}
