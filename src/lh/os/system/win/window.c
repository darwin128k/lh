/**
 * @file window.c
 * @brief Win32 backend for `lh/os/system/window.h`.
 */

#include <lh/core/assert/runtime.h>
#include <lh/core/attribute/unused.h>
#include <lh/core/memory.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/input/contacts.h>
#include <lh/core/input/contacts/initializer.h>
#include <lh/os/system/win/input.h>
#include <lh/os/system/win/kernel32.h>
#include <lh/os/system/win/key.h>
#include <lh/os/system/win/window/glue.h>
#include <lh/os/system/win/window/dib.h>
#include <lh/os/system/win/window/icon.h>
#include <lh/os/system/win/window/layer.h>
#include <lh/os/system/win/window/map.h>
#include <lh/os/system/window.h>
#include <lh/os/tick.h>
#include <lh/core/util/return.h>

LH_OS_SYSTEM_WIN_IMPORT lh_void LH_OS_SYSTEM_WIN_CALL
DragAcceptFiles(lh_os_system_win_hwnd_t hWnd, lh_os_system_win_bool_t fAccept);

LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_uint_t LH_OS_SYSTEM_WIN_CALL
DragQueryFileW(lh_os_system_win_handle_t hDrop, lh_os_system_win_uint_t iFile, lh_wstr_ptr lpszFile,
               lh_os_system_win_uint_t cch);

LH_OS_SYSTEM_WIN_IMPORT lh_void LH_OS_SYSTEM_WIN_CALL
DragFinish(lh_os_system_win_handle_t hDrop);

/** The window class every window of ours is registered under. */
#define LH_OS_SYSTEM_WIN_WINDOW_CLASS_NAME "lh_os_window"

/** The one timer id this backend uses, and the only one a window of ours may own. */
#define LH_OS_SYSTEM_WIN_TIMER_ID 1U

/** The shortest period a Windows timer can be relied on to keep: USER_TIMER_MINIMUM. */
#define LH_OS_SYSTEM_WIN_TIMER_FLOOR_MS 10U

struct lh_os_system_win_native
{
    lh_os_system_win_hwnd_t hwnd;
    lh_byte_t *dib_pixels;
    lh_usize_t dib_capacity;
    lh_os_system_win_layer_t layer;
    lh_bool_t translucent;
    lh_bool_t hovered;
    lh_os_system_win_handle_t icon_big;
    lh_os_system_win_handle_t icon_small;
    lh_os_system_win_hgdi_t cursor;
    int min_width;
    int min_height;
};
typedef struct lh_os_system_win_native lh_os_system_win_native_t;

lh_os_system_win_native_t *
lh_os_system_win_native_from_handle(lh_os_system_window_handle_t handle)
{
    return lh_cast_reinterpret(lh_os_system_win_native_t *, handle);
}

lh_os_system_win_hwnd_t
lh_os_system_win_hwnd_from_handle(lh_os_system_window_handle_t handle)
{
    return lh_os_system_win_native_from_handle(handle)->hwnd;
}

/** Keep @p big and @p small as the icons of @p self, and end the ones it had. */
lh_void
lh_os_system_win_native_set_icons(lh_os_system_win_native_t *self, lh_os_system_win_handle_t big,
                                  lh_os_system_win_handle_t small)
{
    if (lh_null_ne(self->icon_big))
    {
        DestroyIcon(self->icon_big);
    }
    if (lh_null_ne(self->icon_small))
    {
        DestroyIcon(self->icon_small);
    }
    self->icon_big = big;
    self->icon_small = small;
}

/* -- Input / hit map ------------------------------------------------------- */

lh_s32_t
lh_os_system_win_window_hit(lh_os_window_zone_t zone)
{
    switch (zone)
    {
    case lh_os_window_zone_caption:
        return LH_OS_SYSTEM_WIN_HTCAPTION;
    case lh_os_window_zone_left:
        return LH_OS_SYSTEM_WIN_HTLEFT;
    case lh_os_window_zone_right:
        return LH_OS_SYSTEM_WIN_HTRIGHT;
    case lh_os_window_zone_top:
        return LH_OS_SYSTEM_WIN_HTTOP;
    case lh_os_window_zone_bottom:
        return LH_OS_SYSTEM_WIN_HTBOTTOM;
    case lh_os_window_zone_top_left:
        return LH_OS_SYSTEM_WIN_HTTOPLEFT;
    case lh_os_window_zone_top_right:
        return LH_OS_SYSTEM_WIN_HTTOPRIGHT;
    case lh_os_window_zone_bottom_left:
        return LH_OS_SYSTEM_WIN_HTBOTTOMLEFT;
    case lh_os_window_zone_bottom_right:
        return LH_OS_SYSTEM_WIN_HTBOTTOMRIGHT;
    case lh_os_window_zone_client:
    default:
        return LH_OS_SYSTEM_WIN_HTCLIENT;
    }
}

lh_input_coord_t
lh_os_system_win_window_coord_x(lh_os_system_win_lparam_t lparam)
{
    return lh_input_coord_from_int(
        lh_type_cast(int, lh_type_cast(lh_sshort_t, LH_OS_SYSTEM_WIN_LOWORD(lparam))));
}

lh_input_coord_t
lh_os_system_win_window_coord_y(lh_os_system_win_lparam_t lparam)
{
    return lh_input_coord_from_int(
        lh_type_cast(int, lh_type_cast(lh_sshort_t, LH_OS_SYSTEM_WIN_HIWORD(lparam))));
}

/** One mouse event of @p kind about @p button to @p window, at the client point in
   @p lparam, with the buttons in @p wparam held after it. Pointer `0` whatever made it:
   a mouse message the system made out of a touch contact or a pen (Windows 7, or no
   pointer API) says so in its device kind. */
lh_void
lh_os_system_win_window_send_pointer(lh_os_window_t *window, lh_input_kind_t kind,
                                     lh_input_button_t button, lh_os_system_win_wparam_t wparam,
                                     lh_os_system_win_lparam_t lparam)
{
    lh_input_event_t event;

    lh_input_event_init_pointer(lh_addr_of(event), kind,
                                lh_os_system_win_input_device_kind_of_mouse(GetMessageExtraInfo()),
                                0U, button, lh_os_system_win_window_coord_x(lparam),
                                lh_os_system_win_window_coord_y(lparam), lh_os_tick_ms());
    lh_input_event_set_buttons(lh_addr_of(event), lh_os_system_win_input_buttons_of(wparam));
    lh_input_event_set_mods(lh_addr_of(event), lh_os_system_win_input_get_mods());
    lh_os_window_on_native_input(window, lh_addr_of(event));
}

/** The first move since the pointer came: tell @p window it is here, and ask Windows to
   say when it goes, which it does once per asking. */
lh_void
lh_os_system_win_window_track_hover(lh_os_window_t *window, lh_os_system_win_hwnd_t hwnd,
                                    lh_os_system_win_wparam_t wparam,
                                    lh_os_system_win_lparam_t lparam)
{
    lh_os_system_win_native_t *native =
        lh_os_system_win_native_from_handle(lh_os_window_get_native(window));

    lh_return_if(lh_null_eq(native) || native->hovered);
    lh_os_system_win_trackmouseevent_t track;

    lh_memory_set(lh_addr_of(track), sizeof(track), 0);
    track.cbSize = lh_cast_static(lh_os_system_win_dword_t, sizeof(track));
    track.dwFlags = LH_OS_SYSTEM_WIN_TME_LEAVE;
    track.hwndTrack = hwnd;
    native->hovered =
        lh_type_cast(lh_bool_t, TrackMouseEvent(lh_addr_of(track)) != LH_OS_SYSTEM_WIN_FALSE);
    lh_os_system_win_window_send_pointer(window, lh_input_kind_pointer_enter, lh_input_button_none,
                                         wparam, lparam);
}

/** The pointer went: `WM_MOUSELEAVE` has no point, so the one it has now is read. */
lh_void
lh_os_system_win_window_send_leave(lh_os_window_t *window, lh_os_system_win_hwnd_t hwnd)
{
    lh_os_system_win_point_t at = {0, 0};
    lh_input_event_t event;

    GetCursorPos(lh_addr_of(at));
    ScreenToClient(hwnd, lh_addr_of(at));
    lh_input_event_init_pointer(lh_addr_of(event), lh_input_kind_pointer_leave,
                                lh_input_device_kind_mouse, 0U, lh_input_button_none,
                                lh_input_coord_from_int(at.x), lh_input_coord_from_int(at.y),
                                lh_os_tick_ms());
    lh_input_event_set_buttons(lh_addr_of(event), lh_os_window_get_pressed_buttons(window));
    lh_input_event_set_mods(lh_addr_of(event), lh_os_system_win_input_get_mods());
    lh_os_window_on_native_input(window, lh_addr_of(event));
}

/** A button message: the capture follows the buttons, so a drag that leaves the
   window still ends here -- taken on the first press, let go once none is held. */
lh_void
lh_os_system_win_window_send_button(lh_os_window_t *window, lh_os_system_win_hwnd_t hwnd,
                                    lh_os_system_win_uint_t msg, lh_os_system_win_wparam_t wparam,
                                    lh_os_system_win_lparam_t lparam)
{
    const lh_bool_t down = lh_os_system_win_input_is_button_down(msg);

    if (down)
    {
        SetCapture(hwnd);
    }
    lh_os_system_win_window_send_pointer(
        window, down ? lh_input_kind_pointer_down : lh_input_kind_pointer_up,
        lh_os_system_win_input_button_of(msg, wparam), wparam, lparam);
    if (!down && lh_os_system_win_input_buttons_of(wparam) == 0U && GetCapture() == hwnd)
    {
        ReleaseCapture();
    }
}

/** A wheel message: its point is on the screen, the event's in the client. */
lh_void
lh_os_system_win_window_send_wheel(lh_os_window_t *window, lh_os_system_win_hwnd_t hwnd,
                                   lh_os_system_win_uint_t msg, lh_os_system_win_wparam_t wparam,
                                   lh_os_system_win_lparam_t lparam)
{
    lh_os_system_win_point_t cursor;

    cursor.x = lh_type_cast(int, lh_type_cast(lh_sshort_t, LH_OS_SYSTEM_WIN_LOWORD(lparam)));
    cursor.y = lh_type_cast(int, lh_type_cast(lh_sshort_t, LH_OS_SYSTEM_WIN_HIWORD(lparam)));
    ScreenToClient(hwnd, lh_addr_of(cursor));
    {
        lh_s32_t dx;
        lh_s32_t dy;
        lh_input_event_t event;

        lh_os_system_win_input_wheel_of(msg, wparam, lh_addr_of(dx), lh_addr_of(dy));
        lh_input_event_init_wheel(lh_addr_of(event), lh_input_coord_from_int(cursor.x),
                                  lh_input_coord_from_int(cursor.y), dx, dy, lh_os_tick_ms());
        lh_input_event_set_buttons(lh_addr_of(event), lh_os_system_win_input_buttons_of(wparam));
        lh_input_event_set_mods(lh_addr_of(event), lh_os_system_win_input_get_mods());
        lh_os_window_on_native_input(window, lh_addr_of(event));
    }
}

/* -- Touch and pen --------------------------------------------------------- */

/** Whether the pointer API has been looked up in user32 yet: it is there from
   Windows 8 on, and importing it would keep the program from starting on Windows 7
   and XP. */
static lh_bool_t lh_os_system_win_window_pointer_api_looked_up;

/** `GetPointerType`, or null where the system has no pointer API. */
static lh_os_system_win_get_pointer_type_proc_t lh_os_system_win_window_get_pointer_type;

/** `GetPointerInfo`, or null where the system has no pointer API. */
static lh_os_system_win_get_pointer_info_proc_t lh_os_system_win_window_get_pointer_info;

/** The pointer id each live touch contact and pen goes by. One table for the process:
   the system's pointer ids are unique across its windows, and a contact belongs to the
   window it went down on until it goes up. */
static lh_input_contacts_t lh_os_system_win_window_contacts = lh_input_contacts_empty_initializer();

lh_bool_t
lh_os_system_win_window_has_pointer_api(lh_void)
{
    if (!lh_os_system_win_window_pointer_api_looked_up)
    {
        const lh_os_system_win_handle_t user32 = GetModuleHandleA("user32.dll");

        lh_os_system_win_window_pointer_api_looked_up = lh_bool_true;
        if (lh_null_ne(user32))
        {
            lh_os_system_win_window_get_pointer_type = lh_cast_reinterpret(
                lh_os_system_win_get_pointer_type_proc_t, GetProcAddress(user32, "GetPointerType"));
            lh_os_system_win_window_get_pointer_info = lh_cast_reinterpret(
                lh_os_system_win_get_pointer_info_proc_t, GetProcAddress(user32, "GetPointerInfo"));
        }
    }
    return lh_null_ne(lh_ptr_rcast(lh_void, lh_os_system_win_window_get_pointer_type));
}

lh_bool_t
lh_os_system_win_window_is_contact_echo(lh_void)
{
    return lh_type_cast(lh_bool_t,
                        lh_os_system_win_window_has_pointer_api() &&
                            lh_os_system_win_input_is_promoted_mouse(GetMessageExtraInfo()));
}

lh_bool_t
lh_os_system_win_window_read_pointer(lh_os_system_win_pointer_id_t pointer_id,
                                     lh_os_system_win_wparam_t wparam,
                                     lh_os_system_win_lparam_t lparam,
                                     lh_input_device_kind_t *device_kind,
                                     lh_os_system_win_pointer_flags_t *flags,
                                     lh_os_system_win_point_t *at)
{
    lh_os_system_win_pointer_input_type_t type = 0UL;

    lh_os_system_win_pointer_info_t info;
    if (lh_null_ne(lh_ptr_rcast(lh_void, lh_os_system_win_window_get_pointer_info)) &&
        lh_os_system_win_window_get_pointer_info(pointer_id, lh_addr_of(info)))
    {
        lh_ptr_deref(device_kind) =
            lh_os_system_win_input_device_kind_of_pointer_type(info.pointer_type);
        lh_ptr_deref(flags) = info.pointer_flags;
        lh_ptr_deref(at) = info.pixel_location;
        return lh_bool_true;
    }
    lh_return_if(!lh_os_system_win_window_get_pointer_type(pointer_id, lh_addr_of(type)),
                 lh_bool_false);
    lh_ptr_deref(device_kind) = lh_os_system_win_input_device_kind_of_pointer_type(type);
    lh_ptr_deref(flags) = lh_os_system_win_input_pointer_flags_of(wparam);
    at->x = lh_type_cast(int, lh_type_cast(lh_sshort_t, LH_OS_SYSTEM_WIN_LOWORD(lparam)));
    at->y = lh_type_cast(int, lh_type_cast(lh_sshort_t, LH_OS_SYSTEM_WIN_HIWORD(lparam)));
    return lh_bool_true;
}

lh_bool_t
lh_os_system_win_window_contact_pointer(lh_os_system_win_pointer_id_t pointer_id,
                                        lh_input_kind_t kind, lh_input_device_kind_t device_kind,
                                        lh_input_pointer_id_t *pointer)
{
    lh_return_if(kind == lh_input_kind_pointer_down,
                 lh_input_contacts_take(lh_addr_of(lh_os_system_win_window_contacts), pointer_id,
                                        device_kind, pointer));
    return lh_input_contacts_find(lh_addr_of(lh_os_system_win_window_contacts), pointer_id,
                                  pointer);
}

/** A pointer message about a touch contact or a pen, to @p window as an event of the
   pointer id its contact goes by (`1` and up, `0` stays the mouse's), at its client
   point. True when the message is taken. False for one that is left to
   `DefWindowProc`: no pointer API, a mouse or a touchpad (their mouse messages
   follow), a pointer the system and the table both no longer know. */
lh_bool_t
lh_os_system_win_window_send_contact(lh_os_window_t *window, lh_os_system_win_hwnd_t hwnd,
                                     lh_os_system_win_uint_t msg, lh_os_system_win_wparam_t wparam,
                                     lh_os_system_win_lparam_t lparam)
{
    const lh_os_system_win_pointer_id_t pointer_id = LH_OS_SYSTEM_WIN_GET_POINTERID_WPARAM(wparam);
    lh_input_device_kind_t device_kind = lh_input_device_kind_none;
    lh_os_system_win_pointer_flags_t flags = 0U;
    lh_os_system_win_point_t at = {0, 0};
    lh_input_pointer_id_t pointer = 0U;

    lh_return_if(!lh_os_system_win_window_has_pointer_api(), lh_bool_false);
    if (!lh_os_system_win_window_read_pointer(pointer_id, wparam, lparam, lh_addr_of(device_kind),
                                              lh_addr_of(flags), lh_addr_of(at)))
    {
        /* Gone from the system before its message came (a capture change after the
           contact ended): only a contact still in the table is ours to cancel. */
        lh_return_if(!lh_input_contacts_find(lh_addr_of(lh_os_system_win_window_contacts),
                                             pointer_id, lh_addr_of(pointer)),
                     lh_bool_false);
        device_kind = lh_input_contacts_get_device_kind_v(
            lh_addr_of(lh_os_system_win_window_contacts), pointer);
        flags = LH_OS_SYSTEM_WIN_POINTER_FLAG_CANCELED;
    }
    lh_return_if(device_kind != lh_input_device_kind_touch &&
                     device_kind != lh_input_device_kind_pen,
                 lh_bool_false);

    lh_input_kind_t kind =
        lh_os_system_win_input_pointer_kind_of(lh_type_cast(lh_u32_t, msg), flags);
    /* A contact with no id is not delivered at all, and not handed on either: its
       mouse echo would only be skipped. */
    lh_return_if(!lh_os_system_win_window_contact_pointer(pointer_id, kind, device_kind,
                                                          lh_addr_of(pointer)),
                 lh_type_cast(lh_bool_t, kind == lh_input_kind_pointer_down));
    if (kind != lh_input_kind_pointer_cancel)
    {
        ScreenToClient(hwnd, lh_addr_of(at));
    }
    lh_input_event_t event;

    lh_input_event_init_pointer(
        lh_addr_of(event), kind, device_kind, pointer,
        kind == lh_input_kind_pointer_down || kind == lh_input_kind_pointer_up
            ? lh_input_button_primary
            : lh_input_button_none,
        lh_input_coord_from_int(kind == lh_input_kind_pointer_cancel ? 0 : at.x),
        lh_input_coord_from_int(kind == lh_input_kind_pointer_cancel ? 0 : at.y), lh_os_tick_ms());
    lh_input_event_set_buttons(lh_addr_of(event),
                               (flags & LH_OS_SYSTEM_WIN_POINTER_FLAG_INCONTACT) != 0U &&
                                       kind != lh_input_kind_pointer_up &&
                                       kind != lh_input_kind_pointer_cancel
                                   ? lh_input_button_to_mask(lh_input_button_primary)
                                   : 0U);
    lh_input_event_set_mods(lh_addr_of(event), lh_os_system_win_input_get_mods());
    lh_os_window_on_native_input(window, lh_addr_of(event));
    /* After the event, not before it. The table is one for the process, and the handler
       may pump messages: a down that arrives while this up is still in its handler must
       not be given the pointer id this event already carries. The slot is freed once the
       handler returns, including when that handler closed the window. */
    if (kind == lh_input_kind_pointer_up || kind == lh_input_kind_pointer_cancel)
    {
        lh_input_contacts_release(lh_addr_of(lh_os_system_win_window_contacts), pointer);
    }
    return lh_bool_true;
}

/** A key message, plain or with Alt (`WM_SYS*`); the virtual key goes along as the
   scancode, so a key ::lh_key_t has no name for can still be told apart. */
lh_void
lh_os_system_win_window_send_key(lh_os_window_t *window, lh_os_system_win_uint_t msg,
                                 lh_os_system_win_wparam_t wparam, lh_os_system_win_lparam_t lparam)
{
    const lh_u32_t vk = lh_type_cast(lh_u32_t, wparam);
    const lh_bool_t down = lh_type_cast(lh_bool_t, msg == LH_OS_SYSTEM_WIN_WM_KEYDOWN ||
                                                       msg == LH_OS_SYSTEM_WIN_WM_SYSKEYDOWN);

    lh_input_event_t event;
    lh_input_event_init_key(lh_addr_of(event), lh_os_system_win_key_from_vk(vk), down,
                            down ? lh_os_system_win_input_is_repeat(lparam) : lh_bool_false, vk,
                            lh_os_tick_ms());
    lh_input_event_set_mods(lh_addr_of(event), lh_os_system_win_input_get_mods());
    lh_os_window_on_native_input(window, lh_addr_of(event));
}

/** What the system says of the monitor @p owner_hwnd is on, or of the main one for a null
   window; false when it says nothing. */
lh_bool_t
lh_os_system_win_window_read_monitor(lh_os_system_win_hwnd_t owner_hwnd,
                                     lh_os_system_win_monitorinfo_t *info)
{
    lh_os_system_win_handle_t monitor;

    lh_memory_set(info, sizeof(lh_ptr_deref(info)), 0);
    info->cb_size = lh_cast_static(lh_os_system_win_dword_t, sizeof(lh_ptr_deref(info)));
    if (lh_null_ne(owner_hwnd))
    {
        monitor = MonitorFromWindow(owner_hwnd, LH_OS_SYSTEM_WIN_MONITOR_DEFAULTTONEAREST);
    }
    else
    {
        lh_os_system_win_point_t point;

        point.x = 0;
        point.y = 0;
        /* Only the primary display starts at the top-left of the virtual screen,
           so asking which display holds that point with DEFAULTTOPRIMARY asks for
           the one with the taskbar and the Start menu on it. */
        monitor = MonitorFromPoint(point, LH_OS_SYSTEM_WIN_MONITOR_DEFAULTTOPRIMARY);
    }
    return lh_type_cast(lh_bool_t, lh_null_ne(monitor) &&
                                       GetMonitorInfoA(monitor, info) != LH_OS_SYSTEM_WIN_FALSE);
}

lh_void
lh_os_system_win_window_centered_origin(const lh_os_system_win_rect_t *window_rect,
                                        lh_os_system_win_hwnd_t owner_hwnd, int *x, int *y)
{
    lh_os_system_win_monitorinfo_t monitor_info;

    if (!lh_os_system_win_window_read_monitor(owner_hwnd, lh_addr_of(monitor_info)))
    {
        /* Nothing said where to put it, so it goes where the system would have put
           it. A missing monitor is not a reason to open nothing. */
        lh_ptr_deref(x) = LH_OS_SYSTEM_WIN_CW_USEDEFAULT;
        lh_ptr_deref(y) = LH_OS_SYSTEM_WIN_CW_USEDEFAULT;
        return;
    }

    const int centered_x =
        monitor_info.work.left + (monitor_info.work.right - monitor_info.work.left -
                                  (window_rect->right - window_rect->left)) /
                                     2;
    const int centered_y =
        monitor_info.work.top + (monitor_info.work.bottom - monitor_info.work.top -
                                 (window_rect->bottom - window_rect->top)) /
                                    2;

    lh_ptr_deref(x) = centered_x > monitor_info.work.left ? centered_x : monitor_info.work.left;
    lh_ptr_deref(y) = centered_y > monitor_info.work.top ? centered_y : monitor_info.work.top;
}

lh_void
lh_os_system_window_set_corner_radius(lh_os_system_window_handle_t handle, int radius)
{
    if (lh_null_eq(handle))
    {
        return;
    }
    /* A translucent window has the shape of its pixels, and a region would only hide some
       of them. */
    lh_return_if(lh_os_system_win_native_from_handle(handle)->translucent);
    lh_os_system_win_hwnd_t hwnd = lh_os_system_win_hwnd_from_handle(handle);
    if (radius <= 0)
    {
        /* A region is the window's shape, and the shape of the size it was cut for: a
           window that keeps its corners round has to be cut again every time it
           changes size, or it stays the size it was cut at — a maximized window with
           the 800x600 region of its normal state is an 800x600 window in the corner of
           the screen. Radius 0 is therefore not "leave it alone" but "no cut": it is
           what a maximized window is, on every desktop. */
        SetWindowRgn(hwnd, lh_null, LH_OS_SYSTEM_WIN_TRUE);
        return;
    }
    lh_os_system_win_rect_t window;

    if (GetWindowRect(hwnd, lh_addr_of(window)) == 0)
    {
        return;
    }
    /* The region is in window coordinates, whose origin is the window itself — so
       this cuts the corners of the window whatever its frame is, and with a frame of
       the caller's own, where window and client are the same rectangle, the cut lands
       exactly on the corner the app did not paint. right and bottom are exclusive,
       hence +1, and the corner ellipses are asked for by their full width, hence
       radius * 2. The window keeps the region; nothing here has to delete it. */
    lh_os_system_win_handle_t region =
        CreateRoundRectRgn(0, 0, window.right - window.left + 1, window.bottom - window.top + 1,
                           radius * 2, radius * 2);
    if (lh_null_eq(region))
    {
        return;
    }
    SetWindowRgn(hwnd, region, LH_OS_SYSTEM_WIN_TRUE);
}

lh_os_system_win_lresult_t LH_OS_SYSTEM_WIN_CALL
lh_os_system_win_window_proc(lh_os_system_win_hwnd_t hwnd, lh_os_system_win_uint_t msg,
                             lh_os_system_win_wparam_t wparam, lh_os_system_win_lparam_t lparam)
{
    lh_os_window_t *window;

    if (msg == LH_OS_SYSTEM_WIN_WM_NCCREATE)
    {
        const lh_os_system_win_createstructa_t *cs = lh_ptr_rcast(
            const lh_os_system_win_createstructa_t, lh_cast_reinterpret(lh_ptr, lparam));
        window = lh_ptr_rcast(lh_os_window_t, cs->lpCreateParams);
        SetWindowLongPtrA(hwnd, LH_OS_SYSTEM_WIN_GWLP_USERDATA,
                          lh_cast_reinterpret(lh_os_system_win_lparam_t, window));
        if (lh_null_ne(window))
        {
            lh_os_system_win_native_t *native = lh_ptr_rcast(
                lh_os_system_win_native_t, lh_runtime_allocator_alloc_zero(1U, sizeof(*native)));
            if (lh_null_ne(native))
            {
                native->hwnd = hwnd;
                native->translucent =
                    lh_type_cast(lh_bool_t, (cs->dwExStyle & LH_OS_SYSTEM_WIN_WS_EX_LAYERED) != 0U);
                lh_os_window_set_native(window,
                                        lh_cast_reinterpret(lh_os_system_window_handle_t, native));
            }
        }
    }

    window = lh_cast_reinterpret(
        lh_os_window_t *,
        lh_cast_reinterpret(lh_ptr, GetWindowLongPtrA(hwnd, LH_OS_SYSTEM_WIN_GWLP_USERDATA)));

    switch (msg)
    {
    case LH_OS_SYSTEM_WIN_WM_NCHITTEST:
        if (lh_null_ne(window))
        {
            /* The point arrives in screen coordinates; the app thinks in client ones,
               and it is the app that knows what its own chrome is. */
            lh_os_system_win_point_t at;

            at.x =
                lh_cast_static(int, lh_cast_static(lh_sshort_t, LH_OS_SYSTEM_WIN_LOWORD(lparam)));
            at.y =
                lh_cast_static(int, lh_cast_static(lh_sshort_t, LH_OS_SYSTEM_WIN_HIWORD(lparam)));
            ScreenToClient(hwnd, lh_addr_of(at));
            return lh_os_system_win_window_hit(lh_os_window_zone_at(window, at.x, at.y));
        }
        break;
    case LH_OS_SYSTEM_WIN_WM_SIZE:
        if (lh_null_ne(window))
        {
            /* The low word of wParam says why the window changed size; the size it
               carries is the *window*, not the client, so with a frame of the system
               on it the two differ by the frame. The app draws into and hit-tests
               the client, so that is what a resize has to report, and GetClientRect
               is already the truth by the time this message arrives.

               It also fixes the first message of a window's life: creation sends its
               size before the one the window was created with is applied, and that
               message carries 0x0 for a window that is a moment later 800x600. A
               window with a frame of its own gets no WM_NCPAINT and no frame to hear
               about, so this is also the only way it learns that it is now a
               different size or that it is maximized. */
            lh_os_system_win_rect_t client;
            const int reason = lh_cast_static(int, LH_OS_SYSTEM_WIN_LOWORD(wparam));

            if (GetClientRect(hwnd, lh_addr_of(client)))
            {
                lh_os_window_on_native_resize(
                    window, lh_cast_static(int, client.right), lh_cast_static(int, client.bottom),
                    lh_cast_static(lh_bool_t, reason == LH_OS_SYSTEM_WIN_SIZE_MAXIMIZED));
                /* The cut follows the size, and is gone while the window is maximized:
                   both are things about this window's shape, not about the app that
                   drew it, so they belong here rather than in every app that resizes. */
                lh_os_system_window_set_corner_radius(lh_os_window_get_native(window),
                                                      reason == LH_OS_SYSTEM_WIN_SIZE_MAXIMIZED
                                                          ? 0
                                                          : lh_os_window_get_corner(window));
            }
        }
        return 0;
    case LH_OS_SYSTEM_WIN_WM_LBUTTONDOWN:
    case LH_OS_SYSTEM_WIN_WM_RBUTTONDOWN:
    case LH_OS_SYSTEM_WIN_WM_MBUTTONDOWN:
    case LH_OS_SYSTEM_WIN_WM_XBUTTONDOWN:
    case LH_OS_SYSTEM_WIN_WM_LBUTTONUP:
    case LH_OS_SYSTEM_WIN_WM_RBUTTONUP:
    case LH_OS_SYSTEM_WIN_WM_MBUTTONUP:
    case LH_OS_SYSTEM_WIN_WM_XBUTTONUP:
        /* A press the system made out of a contact the pointer messages delivered
           is not a second press. */
        if (lh_null_ne(window) && !lh_os_system_win_window_is_contact_echo())
        {
            lh_os_system_win_window_send_button(window, hwnd, msg, wparam, lparam);
        }
        /* An X button message says it was handled by returning TRUE, every other by 0. */
        return msg == LH_OS_SYSTEM_WIN_WM_XBUTTONDOWN || msg == LH_OS_SYSTEM_WIN_WM_XBUTTONUP
                   ? LH_OS_SYSTEM_WIN_TRUE
                   : 0;
    case LH_OS_SYSTEM_WIN_WM_MOUSEMOVE:
        if (lh_null_ne(window) && !lh_os_system_win_window_is_contact_echo())
        {
            lh_os_system_win_window_track_hover(window, hwnd, wparam, lparam);
            lh_os_system_win_window_send_pointer(window, lh_input_kind_pointer_move,
                                                 lh_input_button_none, wparam, lparam);
        }
        return 0;
    case LH_OS_SYSTEM_WIN_WM_MOUSELEAVE:
        if (lh_null_ne(window) && lh_null_ne(lh_os_window_get_native(window)))
        {
            lh_os_system_win_native_from_handle(lh_os_window_get_native(window))->hovered =
                lh_bool_false;
            lh_os_system_win_window_send_leave(window, hwnd);
        }
        return 0;
    case LH_OS_SYSTEM_WIN_WM_CAPTURECHANGED:
        /* Another window took the mouse while a button was held here: that press is
           never going to be released to us, so it is cancelled rather than left down.
           Our own ReleaseCapture comes after the last button went up, with none held. */
        if (lh_null_ne(window) && lh_cast_reinterpret(lh_os_system_win_hwnd_t, lparam) != hwnd &&
            lh_os_window_get_pressed_buttons(window) != 0U)
        {
            lh_os_system_win_window_send_pointer(window, lh_input_kind_pointer_cancel,
                                                 lh_input_button_none, 0U, 0);
        }
        return 0;
    case LH_OS_SYSTEM_WIN_WM_POINTERDOWN:
    case LH_OS_SYSTEM_WIN_WM_POINTERUPDATE:
    case LH_OS_SYSTEM_WIN_WM_POINTERUP:
    case LH_OS_SYSTEM_WIN_WM_POINTERCAPTURECHANGED:
        if (lh_null_ne(window) &&
            lh_os_system_win_window_send_contact(window, hwnd, msg, wparam, lparam))
        {
            return 0;
        }
        break;
    case LH_OS_SYSTEM_WIN_WM_MOUSEWHEEL:
    case LH_OS_SYSTEM_WIN_WM_MOUSEHWHEEL:
        if (lh_null_ne(window))
        {
            lh_os_system_win_window_send_wheel(window, hwnd, msg, wparam, lparam);
        }
        return 0;
    case LH_OS_SYSTEM_WIN_WM_KEYDOWN:
    case LH_OS_SYSTEM_WIN_WM_KEYUP:
        if (lh_null_ne(window))
        {
            lh_os_system_win_window_send_key(window, msg, wparam, lparam);
        }
        return 0;
    case LH_OS_SYSTEM_WIN_WM_SYSKEYDOWN:
    case LH_OS_SYSTEM_WIN_WM_SYSKEYUP:
        /* Heard, and then still handed on: Alt+F4 and the system menu live there. */
        if (lh_null_ne(window))
        {
            lh_os_system_win_window_send_key(window, msg, wparam, lparam);
        }
        break;
    case LH_OS_SYSTEM_WIN_WM_CHAR:
        if (lh_null_ne(window))
        {
            const lh_u32_t code = lh_os_system_win_text_from_char(lh_type_cast(lh_u32_t, wparam));

            if (lh_os_system_win_is_text(code))
            {
                lh_input_event_t event;

                lh_input_event_init_text(lh_addr_of(event), code, lh_os_tick_ms());
                lh_input_event_set_mods(lh_addr_of(event), lh_os_system_win_input_get_mods());
                lh_os_window_on_native_input(window, lh_addr_of(event));
            }
        }
        return 0;
    case LH_OS_SYSTEM_WIN_WM_SETFOCUS:
    case LH_OS_SYSTEM_WIN_WM_KILLFOCUS:
        if (lh_null_ne(window))
        {
            lh_input_event_t event;

            lh_input_event_init(lh_addr_of(event),
                                msg == LH_OS_SYSTEM_WIN_WM_SETFOCUS ? lh_input_kind_focus_in
                                                                    : lh_input_kind_focus_out,
                                lh_input_device_kind_keyboard, lh_os_tick_ms());
            lh_os_window_on_native_input(window, lh_addr_of(event));
        }
        return 0;
    case LH_OS_SYSTEM_WIN_WM_TIMER:
        if (lh_null_ne(window))
        {
            /* Every timer id is delivered to the window, and only one is ours. A timer
               another piece of code put on this window must not be read as the app's
               tick -- the callback would then run at that one's period, which is the one
               number the app chose not to. */
            if (lh_cast_static(lh_os_system_win_uintptr_t, wparam) ==
                lh_cast_static(lh_os_system_win_uintptr_t, LH_OS_SYSTEM_WIN_TIMER_ID))
            {
                lh_os_window_on_native_tick(window);
            }
        }
        return 0;
    case LH_OS_SYSTEM_WIN_WM_SETCURSOR:
        if (lh_null_ne(window) && LH_OS_SYSTEM_WIN_LOWORD(lparam) == LH_OS_SYSTEM_WIN_HTCLIENT)
        {
            lh_os_system_win_native_t *native =
                lh_os_system_win_native_from_handle(lh_os_window_get_native(window));
            if (lh_null_ne(native) && lh_null_ne(native->cursor))
            {
                SetCursor(native->cursor);
                return LH_OS_SYSTEM_WIN_TRUE;
            }
        }
        break;
    case LH_OS_SYSTEM_WIN_WM_GETMINMAXINFO:
        if (lh_null_ne(window))
        {
            lh_os_system_win_native_t *native =
                lh_os_system_win_native_from_handle(lh_os_window_get_native(window));
            if (lh_null_ne(native) && (native->min_width > 0 || native->min_height > 0))
            {
                lh_os_system_win_minmaxinfo_t *info =
                    lh_cast_reinterpret(lh_os_system_win_minmaxinfo_t *, lparam);
                lh_os_system_win_rect_t rect = {0, 0, native->min_width, native->min_height};
                const lh_os_system_win_dword_t style = lh_cast_static(
                    lh_os_system_win_dword_t, GetWindowLongA(hwnd, LH_OS_SYSTEM_WIN_GWL_STYLE));

                AdjustWindowRect(lh_addr_of(rect), style, LH_OS_SYSTEM_WIN_FALSE);
                if (native->min_width > 0)
                {
                    info->min_track_size.x = rect.right - rect.left;
                }
                if (native->min_height > 0)
                {
                    info->min_track_size.y = rect.bottom - rect.top;
                }
                return 0;
            }
        }
        break;
    case LH_OS_SYSTEM_WIN_WM_PAINT:
        if (lh_null_ne(window) &&
            lh_null_ne(lh_ptr_rcast(lh_void, lh_os_window_get_on_paint_fn(window))))
        {
            lh_os_system_win_paintstruct_t ps;

            BeginPaint(hwnd, lh_addr_of(ps));
            lh_os_window_on_native_paint(window);
            EndPaint(hwnd, lh_addr_of(ps));
            return 0;
        }
        break;
    case LH_OS_SYSTEM_WIN_WM_DROPFILES:
        if (lh_null_ne(window))
        {
            lh_os_system_win_handle_t hdrop = lh_cast_reinterpret(lh_os_system_win_handle_t, wparam);
            const lh_os_system_win_uint_t count = DragQueryFileW(hdrop, 0xFFFFFFFFU, lh_null, 0U);

            if (count > 0U)
            {
                lh_str_view_t *views = lh_ptr_rcast(
                    lh_str_view_t,
                    lh_runtime_allocator_try_alloc(count * sizeof(lh_str_view_t)));
                lh_char_t **bufs = lh_ptr_rcast(
                    lh_char_t *, lh_runtime_allocator_try_alloc(count * sizeof(lh_char_t *)));

                if (lh_null_ne(views) && lh_null_ne(bufs))
                {
                    lh_usize_t valid = 0U;

                    for (lh_os_system_win_uint_t i = 0U; i < count; ++i)
                    {
                        const lh_os_system_win_uint_t wlen = DragQueryFileW(hdrop, i, lh_null, 0U);
                        wchar_t *wbuf = lh_ptr_rcast(
                            wchar_t,
                            lh_runtime_allocator_try_alloc((wlen + 1U) * sizeof(wchar_t)));

                        if (lh_null_eq(wbuf))
                        {
                            continue;
                        }
                        if (DragQueryFileW(hdrop, i, wbuf, wlen + 1U) > 0U)
                        {
                            const int bytes = WideCharToMultiByte(
                                LH_OS_SYSTEM_WIN_CP_UTF8, 0U, wbuf, -1, lh_null, 0, lh_null,
                                lh_null);
                            if (bytes > 1)
                            {
                                lh_char_t *utf8 = lh_ptr_rcast(
                                    lh_char_t,
                                    lh_runtime_allocator_try_alloc(lh_cast_static(lh_usize_t, bytes)));
                                if (lh_null_ne(utf8) &&
                                    WideCharToMultiByte(LH_OS_SYSTEM_WIN_CP_UTF8, 0U, wbuf, -1, utf8,
                                                        bytes, lh_null, lh_null) > 0)
                                {
                                    bufs[valid] = utf8;
                                    lh_str_view_init(lh_addr_of(views[valid]), utf8);
                                    ++valid;
                                }
                                else
                                {
                                    lh_runtime_allocator_free(utf8);
                                }
                            }
                        }
                        lh_runtime_allocator_free(wbuf);
                    }
                    if (valid > 0U)
                    {
                        lh_os_window_on_native_drop_files(window, views, valid);
                    }
                    for (lh_usize_t i = 0U; i < valid; ++i)
                    {
                        lh_runtime_allocator_free(bufs[i]);
                    }
                }
                lh_runtime_allocator_free(bufs);
                lh_runtime_allocator_free(views);
            }
            DragFinish(hdrop);
            return 0;
        }
        break;
    case LH_OS_SYSTEM_WIN_WM_CLOSE:
        /* The caption, Alt+F4 and the task bar all end here; `DefWindowProc` destroys. */
        if (lh_null_ne(window) && !lh_os_window_can_close(window))
        {
            return 0;
        }
        break;
    case LH_OS_SYSTEM_WIN_WM_DESTROY:
        if (lh_null_ne(window))
        {
            lh_ptr native = lh_os_window_get_native(window);
            lh_os_window_on_native_destroy(window);
            if (lh_null_ne(native))
            {
                lh_os_system_win_native_t *state = lh_ptr_rcast(lh_os_system_win_native_t, native);
                lh_runtime_allocator_free(state->dib_pixels);
                lh_os_system_win_layer_deinit(lh_addr_of(state->layer));
                lh_os_system_win_native_set_icons(state, lh_null, lh_null);
            }
            lh_runtime_allocator_free(native);
        }
        return 0;
    default:
        break;
    }

    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/** Register the window class once per process; its atom, or 0 on failure. */
lh_os_system_win_atom_t
lh_os_system_win_window_register_class(lh_os_system_win_hinstance_t instance)
{
    static lh_os_system_win_atom_t atom;

    if (atom != 0)
    {
        return atom;
    }

    lh_os_system_win_wndclassexa_t wc;

    lh_memory_set(lh_addr_of(wc), sizeof(wc), 0);
    wc.cbSize = sizeof(wc);
    wc.style = LH_OS_SYSTEM_WIN_CS_HREDRAW | LH_OS_SYSTEM_WIN_CS_VREDRAW;
    wc.lpfnWndProc = lh_os_system_win_window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorA(lh_null, LH_OS_SYSTEM_WIN_IDC_ARROW);
    wc.hbrBackground = lh_null;
    wc.lpszClassName = LH_OS_SYSTEM_WIN_WINDOW_CLASS_NAME;
    atom = RegisterClassExA(lh_addr_of(wc));
    return atom;
}

lh_os_system_window_handle_t
lh_os_system_window_open(const lh_char_t *title, int width, int height, lh_ptr user,
                         lh_os_system_window_handle_t owner, lh_os_window_frame_t frame, int corner,
                         lh_bool_t translucent, lh_os_window_placement_t placement)
{
    lh_assert_runtime_ref(title);
    if (width <= 0 || height <= 0)
    {
        return LH_OS_SYSTEM_WINDOW_HANDLE_INVALID;
    }

    lh_os_system_win_hinstance_t instance = GetModuleHandleA(lh_null);

    if (lh_os_system_win_window_register_class(instance) == 0)
    {
        return LH_OS_SYSTEM_WINDOW_HANDLE_INVALID;
    }

    lh_os_system_win_hwnd_t owner_hwnd =
        lh_null_eq(owner) ? lh_null : lh_os_system_win_hwnd_from_handle(owner);
    /* A frame of the caller's own means no OS frame at all. WS_POPUP draws nothing,
       so the client is the whole window and width x height stays the client size with
       no AdjustWindowRect to undo; WS_EX_APPWINDOW keeps it in the taskbar, which
       WS_POPUP alone would drop from the taskbar entirely. */
    lh_bool_t own_frame = frame == lh_os_window_frame_own ? lh_bool_true : lh_bool_false;
    lh_os_system_win_dword_t style =
        own_frame ? LH_OS_SYSTEM_WIN_WS_POPUP : LH_OS_SYSTEM_WIN_WS_OVERLAPPEDWINDOW;
    lh_os_system_win_dword_t ex_style = own_frame ? LH_OS_SYSTEM_WIN_WS_EX_APPWINDOW : 0;

    if (own_frame && translucent)
    {
        ex_style |= LH_OS_SYSTEM_WIN_WS_EX_LAYERED;
    }
    lh_os_system_win_rect_t rect;

    rect.left = 0;
    rect.top = 0;
    rect.right = width;
    rect.bottom = height;
    AdjustWindowRect(lh_addr_of(rect), style, LH_OS_SYSTEM_WIN_FALSE);

    int x = LH_OS_SYSTEM_WIN_CW_USEDEFAULT;
    int y = LH_OS_SYSTEM_WIN_CW_USEDEFAULT;

    /* The outer rectangle is known by now, and that is what has to be centred: the
       work area is in screen coordinates, the same ones this call passes. */
    if (placement == lh_os_window_placement_center)
    {
        lh_os_system_win_window_centered_origin(lh_addr_of(rect), owner_hwnd, lh_addr_of(x),
                                                lh_addr_of(y));
    }

    lh_os_system_win_hwnd_t hwnd = CreateWindowExA(
        ex_style, LH_OS_SYSTEM_WIN_WINDOW_CLASS_NAME, title, style, x, y, rect.right - rect.left,
        rect.bottom - rect.top, owner_hwnd, lh_null, instance, user);
    if (lh_null_ne(hwnd))
    {
        DragAcceptFiles(hwnd, LH_OS_SYSTEM_WIN_TRUE);
    }
    if (hwnd == lh_null)
    {
        return LH_OS_SYSTEM_WINDOW_HANDLE_INVALID;
    }

    if (lh_null_eq(lh_os_window_get_native(lh_ptr_rcast(lh_os_window_t, user))))
    {
        DestroyWindow(hwnd);
        return LH_OS_SYSTEM_WINDOW_HANDLE_INVALID;
    }

    lh_os_system_window_set_corner_radius(
        lh_os_window_get_native(lh_ptr_rcast(lh_os_window_t, user)), corner);

    ShowWindow(hwnd, LH_OS_SYSTEM_WIN_SW_SHOW);
    UpdateWindow(hwnd);
    return lh_os_window_get_native(lh_ptr_rcast(lh_os_window_t, user));
}

lh_void
lh_os_system_window_minimize(lh_os_system_window_handle_t handle)
{
    if (lh_null_eq(handle))
    {
        return;
    }
    lh_os_system_win_hwnd_t hwnd = lh_os_system_win_hwnd_from_handle(handle);
    ShowWindow(hwnd, LH_OS_SYSTEM_WIN_SW_MINIMIZE);
}

lh_void
lh_os_system_window_set_maximized(lh_os_system_window_handle_t handle, lh_bool_t maximized)
{
    if (lh_null_eq(handle))
    {
        return;
    }
    lh_os_system_win_hwnd_t hwnd = lh_os_system_win_hwnd_from_handle(handle);
    ShowWindow(hwnd, maximized ? LH_OS_SYSTEM_WIN_SW_MAXIMIZE : LH_OS_SYSTEM_WIN_SW_RESTORE);
}

lh_bool_t
lh_os_system_window_is_valid(lh_os_system_window_handle_t handle)
{
    return lh_cast_static(lh_bool_t, lh_null_ne(handle));
}

lh_void
lh_os_system_window_set_enabled(lh_os_system_window_handle_t handle, lh_bool_t enabled)
{
    if (lh_null_eq(handle))
    {
        return;
    }
    lh_os_system_win_hwnd_t hwnd = lh_os_system_win_hwnd_from_handle(handle);
    EnableWindow(hwnd, enabled ? LH_OS_SYSTEM_WIN_TRUE : LH_OS_SYSTEM_WIN_FALSE);
}

lh_void
lh_os_system_window_close(lh_os_system_window_handle_t handle)
{
    if (lh_null_eq(handle))
    {
        return;
    }
    lh_os_system_win_hwnd_t hwnd = lh_os_system_win_hwnd_from_handle(handle);
    DestroyWindow(hwnd);
}

lh_os_system_window_pump_result_t
lh_os_system_window_pump_wait(lh_tick_t timeout_ms)
{
    lh_os_system_win_dword_t wait = (timeout_ms == LH_TICK_T_MAX)
                                        ? LH_OS_SYSTEM_WIN_INFINITE
                                        : lh_cast_static(lh_os_system_win_dword_t, timeout_ms);
    lh_os_system_win_dword_t result = MsgWaitForMultipleObjects(0, lh_null, LH_OS_SYSTEM_WIN_FALSE,
                                                                wait, LH_OS_SYSTEM_WIN_QS_ALLINPUT);

    if (result == LH_OS_SYSTEM_WIN_WAIT_TIMEOUT)
    {
        return lh_os_system_window_pump_timeout;
    }

    lh_bool_t saw_message = lh_bool_false;
    lh_os_system_win_msg_t msg;

    while (PeekMessageA(lh_addr_of(msg), lh_null, 0, 0, LH_OS_SYSTEM_WIN_PM_REMOVE))
    {
        if (msg.message == LH_OS_SYSTEM_WIN_WM_QUIT)
        {
            return lh_os_system_window_pump_quit;
        }
        TranslateMessage(lh_addr_of(msg));
        DispatchMessageA(lh_addr_of(msg));
        saw_message = lh_bool_true;
    }
    return saw_message ? lh_os_system_window_pump_message : lh_os_system_window_pump_timeout;
}

lh_void
lh_os_system_window_post_quit(void)
{
    PostQuitMessage(0);
}

/** The one timer id this backend uses, and the only one a window of ours may own. */
#define LH_OS_SYSTEM_WIN_TIMER_ID 1U

/** The shortest period a Windows timer can be relied on to keep: USER_TIMER_MINIMUM. */
#define LH_OS_SYSTEM_WIN_TIMER_FLOOR_MS 10U

lh_void
lh_os_system_window_set_timer(lh_os_system_window_handle_t handle, lh_u32_t ms)
{
    if (lh_null_eq(handle))
    {
        return;
    }
    lh_os_system_win_hwnd_t hwnd = lh_os_system_win_hwnd_from_handle(handle);
    if (ms == 0U)
    {
        KillTimer(hwnd, LH_OS_SYSTEM_WIN_TIMER_ID);
        return;
    }
    /* Not `SetTimer`'s return value that matters: `SetTimer` returns an id, and **0**
       means the timer could not be made -- not the id it was given, so a window that
       silently stopped ticking looks exactly like a window whose timer never fired.
       Retried at the system's floor rather than left dead: a caller asking for 1 ms on
       a system whose resolution is 15.6 ms asked for as fast as it can, and refusing
       turns a too-fast request into no timer at all. */
    if (SetTimer(hwnd, LH_OS_SYSTEM_WIN_TIMER_ID, lh_cast_static(lh_os_system_win_uint_t, ms),
                 lh_null) == 0)
    {
        SetTimer(hwnd, LH_OS_SYSTEM_WIN_TIMER_ID,
                 lh_cast_static(lh_os_system_win_uint_t, LH_OS_SYSTEM_WIN_TIMER_FLOOR_MS), lh_null);
    }
}

lh_bool_t
lh_os_system_win_window_present(lh_ptr native_handle, const lh_os_window_surface_t *surface,
                                const lh_math_rect_t *damage)
{
    lh_return_if(lh_null_eq(native_handle) || lh_null_eq(surface) ||
                     lh_null_eq(lh_os_window_surface_get_pixels(surface)),
                 lh_bool_false);
    lh_os_system_win_native_t *native = lh_ptr_rcast(lh_os_system_win_native_t, native_handle);
    const lh_u32_t surface_width = lh_os_window_surface_get_width(surface);
    const lh_u32_t surface_height = lh_os_window_surface_get_height(surface);
    const lh_usize_t source_stride = lh_os_window_surface_get_stride(surface);
    lh_return_if(surface_width == 0U || surface_height == 0U ||
                     source_stride < lh_type_cast(lh_usize_t, surface_width) * 4U,
                 lh_bool_false);

    lh_os_system_win_rect_t client;
    lh_return_if(!GetClientRect(native->hwnd, lh_addr_of(client)), lh_bool_false);
    int x0 = 0;
    int y0 = 0;
    int x1 = lh_cast_static(int, surface_width);
    int y1 = lh_cast_static(int, surface_height);
    if (damage != lh_null && !lh_math_rect_is_empty(damage))
    {
        const lh_s64_t dx = lh_type_cast(lh_s64_t, lh_math_rect_get_x(damage));
        const lh_s64_t dy = lh_type_cast(lh_s64_t, lh_math_rect_get_y(damage));
        const lh_s64_t dw = lh_type_cast(lh_s64_t, lh_math_rect_get_width(damage));
        const lh_s64_t dh = lh_type_cast(lh_s64_t, lh_math_rect_get_height(damage));
        const lh_s64_t fx = dx + dw;
        const lh_s64_t fy = dy + dh;
        x0 = dx > 0 ? lh_cast_static(int, dx) : 0;
        y0 = dy > 0 ? lh_cast_static(int, dy) : 0;
        x1 = fx < lh_type_cast(lh_s64_t, surface_width) ? lh_cast_static(int, fx)
                                                        : lh_cast_static(int, surface_width);
        y1 = fy < lh_type_cast(lh_s64_t, surface_height) ? lh_cast_static(int, fy)
                                                         : lh_cast_static(int, surface_height);
    }
    if (x1 > client.right)
    {
        x1 = client.right;
    }
    if (y1 > client.bottom)
    {
        y1 = client.bottom;
    }
    lh_return_if(x0 >= x1 || y0 >= y1, lh_bool_true);
    if (native->translucent)
    {
        lh_return_if(!lh_os_system_win_layer_try_resize(lh_addr_of(native->layer), client.right,
                                                        client.bottom),
                     lh_bool_false);
        lh_os_system_win_layer_copy(lh_addr_of(native->layer), surface, x0, y0, x1, y1);
        return lh_os_system_win_layer_show(lh_addr_of(native->layer), native->hwnd);
    }
    const lh_usize_t row_bytes = lh_type_cast(lh_usize_t, x1 - x0) * 4U;
    const lh_usize_t block_size = row_bytes * lh_type_cast(lh_usize_t, y1 - y0);
    if (native->dib_capacity < block_size)
    {
        lh_byte_t *pixels =
            lh_ptr_rcast(lh_byte_t, lh_runtime_allocator_realloc(native->dib_pixels,
                                                                 native->dib_capacity, block_size));
        lh_return_if(lh_null_eq(pixels), lh_bool_false);
        native->dib_pixels = pixels;
        native->dib_capacity = block_size;
    }
    const lh_byte_t *source = lh_os_window_surface_get_pixels(surface);
    for (int y = y0; y < y1; ++y)
    {
        const lh_byte_t *source_row = source + lh_type_cast(lh_usize_t, y) * source_stride +
                                      lh_type_cast(lh_usize_t, x0) * 4U;
        lh_byte_t *target_row = native->dib_pixels + lh_type_cast(lh_usize_t, y - y0) * row_bytes;
        for (int x = x0; x < x1; ++x)
        {
            target_row[0] = source_row[2];
            target_row[1] = source_row[1];
            target_row[2] = source_row[0];
            target_row[3] = source_row[3];
            source_row += 4U;
            target_row += 4U;
        }
    }
    lh_os_system_win_bitmap_info_header_t info;

    lh_os_system_win_bitmap_info_header_init(lh_addr_of(info), x1 - x0, y1 - y0);
    lh_ptr dc = GetDC(native->hwnd);
    lh_return_if(lh_null_eq(dc), lh_bool_false);
    const lh_int_t result =
        StretchDIBits(dc, x0, y0, x1 - x0, y1 - y0, 0, 0, x1 - x0, y1 - y0, native->dib_pixels,
                      lh_addr_of(info), LH_OS_SYSTEM_WIN_DIB_RGB_COLORS, LH_OS_SYSTEM_WIN_SRCCOPY);
    ReleaseDC(native->hwnd, dc);
    return lh_cast_static(lh_bool_t, result != 0);
}

lh_bool_t
lh_os_system_window_get_client_size(lh_os_system_window_handle_t handle, int *width, int *height)
{
    lh_return_if(lh_null_eq(handle) || lh_null_eq(width) || lh_null_eq(height), lh_bool_false);
    lh_os_system_win_hwnd_t hwnd = lh_os_system_win_hwnd_from_handle(handle);
    lh_os_system_win_rect_t client;

    lh_return_if(GetClientRect(hwnd, lh_addr_of(client)) == 0, lh_bool_false);
    lh_ptr_deref(width) = client.right - client.left;
    lh_ptr_deref(height) = client.bottom - client.top;
    return lh_bool_true;
}

lh_bool_t
lh_os_system_window_get_position(lh_os_system_window_handle_t handle, int *x, int *y)
{
    lh_return_if(lh_null_eq(handle) || lh_null_eq(x) || lh_null_eq(y), lh_bool_false);
    lh_os_system_win_hwnd_t hwnd = lh_os_system_win_hwnd_from_handle(handle);
    lh_os_system_win_rect_t window;

    lh_return_if(GetWindowRect(hwnd, lh_addr_of(window)) == 0, lh_bool_false);
    lh_ptr_deref(x) = window.left;
    lh_ptr_deref(y) = window.top;
    return lh_bool_true;
}

lh_void
lh_os_system_window_set_topmost(lh_os_system_window_handle_t handle, lh_bool_t topmost)
{
    lh_return_if(lh_null_eq(handle));
    SetWindowPos(lh_os_system_win_hwnd_from_handle(handle),
                 topmost ? LH_OS_SYSTEM_WIN_HWND_TOPMOST : LH_OS_SYSTEM_WIN_HWND_NOTOPMOST, 0, 0, 0,
                 0,
                 LH_OS_SYSTEM_WIN_SWP_NOMOVE | LH_OS_SYSTEM_WIN_SWP_NOSIZE |
                     LH_OS_SYSTEM_WIN_SWP_NOACTIVATE);
}

lh_void
lh_os_system_window_set_icon(lh_os_system_window_handle_t handle,
                             const lh_os_window_surface_t *icon)
{
    lh_return_if(lh_null_eq(handle) || !lh_os_window_surface_is_valid(icon));
    lh_os_system_win_native_t *native = lh_os_system_win_native_from_handle(handle);
    lh_os_system_win_handle_t big =
        lh_os_system_win_icon_create(icon, GetSystemMetrics(LH_OS_SYSTEM_WIN_SM_CXICON));
    lh_os_system_win_handle_t small =
        lh_os_system_win_icon_create(icon, GetSystemMetrics(LH_OS_SYSTEM_WIN_SM_CXSMICON));

    SendMessageA(native->hwnd, LH_OS_SYSTEM_WIN_WM_SETICON, LH_OS_SYSTEM_WIN_ICON_BIG,
                 lh_cast_reinterpret(lh_os_system_win_lparam_t, big));
    SendMessageA(native->hwnd, LH_OS_SYSTEM_WIN_WM_SETICON, LH_OS_SYSTEM_WIN_ICON_SMALL,
                 lh_cast_reinterpret(lh_os_system_win_lparam_t, small));
    /* Only now: until told of the new ones the window still showed the old. */
    lh_os_system_win_native_set_icons(native, big, small);
}

lh_void
lh_os_system_window_start_move(lh_os_system_window_handle_t handle)
{
    lh_return_if(lh_null_eq(handle));
    lh_os_system_win_hwnd_t hwnd = lh_os_system_win_hwnd_from_handle(handle);

    /* The press took the capture, and the move needs it: letting it go is also what
       cancels the press for the application (WM_CAPTURECHANGED). The call returns when
       the move is over; Windows pumps messages itself meanwhile, the timer among them. */
    ReleaseCapture();
    SendMessageA(hwnd, LH_OS_SYSTEM_WIN_WM_SYSCOMMAND,
                 LH_OS_SYSTEM_WIN_SC_MOVE | LH_OS_SYSTEM_WIN_HTCAPTION, 0);
}

lh_bool_t
lh_os_system_window_get_work_area(lh_math_rect_t *area)
{
    lh_os_system_win_monitorinfo_t info;

    lh_return_if(lh_null_eq(area) ||
                     !lh_os_system_win_window_read_monitor(lh_null, lh_addr_of(info)),
                 lh_bool_false);
    lh_math_rect_init(area, info.work.left, info.work.top, info.work.right - info.work.left,
                      info.work.bottom - info.work.top);
    return lh_bool_true;
}

lh_void
lh_os_system_window_set_title(lh_os_system_window_handle_t handle, const lh_char_t *title)
{
    lh_return_if(lh_null_eq(handle) || lh_null_eq(title));
    lh_os_system_win_hwnd_t hwnd = lh_os_system_win_hwnd_from_handle(handle);
    lh_int_t units = MultiByteToWideChar(LH_OS_SYSTEM_WIN_CP_UTF8, 0U, title, -1, lh_null, 0);

    lh_return_if(units <= 0);
    lh_wchar_t stack_buf[256];
    lh_wchar_t *wide = stack_buf;

    if (lh_cast_static(lh_usize_t, units) > (sizeof(stack_buf) / sizeof(stack_buf[0])))
    {
        wide = lh_ptr_cast(
            lh_wchar_t,
            lh_runtime_allocator_try_alloc(lh_cast_static(lh_usize_t, units) * sizeof(lh_wchar_t)));
        lh_return_if(lh_null_eq(wide));
    }
    if (MultiByteToWideChar(LH_OS_SYSTEM_WIN_CP_UTF8, 0U, title, -1, wide, units) > 0)
    {
        SetWindowTextW(hwnd, wide);
    }
    if (wide != stack_buf)
    {
        lh_runtime_allocator_free(wide);
    }
}

lh_str_cptr
lh_os_system_win_cursor_id(lh_os_window_cursor_t cursor)
{
    switch (cursor)
    {
    case lh_os_window_cursor_text:
        return LH_OS_SYSTEM_WIN_IDC_IBEAM;
    case lh_os_window_cursor_pointer:
        return LH_OS_SYSTEM_WIN_IDC_HAND;
    case lh_os_window_cursor_resize_ns:
        return LH_OS_SYSTEM_WIN_IDC_SIZENS;
    case lh_os_window_cursor_resize_ew:
        return LH_OS_SYSTEM_WIN_IDC_SIZEWE;
    case lh_os_window_cursor_wait:
        return LH_OS_SYSTEM_WIN_IDC_WAIT;
    case lh_os_window_cursor_default:
    default:
        return LH_OS_SYSTEM_WIN_IDC_ARROW;
    }
}

lh_void
lh_os_system_window_set_cursor(lh_os_system_window_handle_t handle, lh_os_window_cursor_t cursor)
{
    lh_return_if(lh_null_eq(handle));
    lh_os_system_win_native_t *native = lh_os_system_win_native_from_handle(handle);
    lh_os_system_win_hgdi_t hcursor = LoadCursorA(lh_null, lh_os_system_win_cursor_id(cursor));

    if (lh_null_eq(hcursor))
    {
        hcursor = LoadCursorA(lh_null, LH_OS_SYSTEM_WIN_IDC_ARROW);
    }
    native->cursor = hcursor;
    if (native->hovered && lh_null_ne(hcursor))
    {
        SetCursor(hcursor);
    }
}

lh_void
lh_os_system_window_set_min_size(lh_os_system_window_handle_t handle, int min_width,
                                 int min_height)
{
    lh_return_if(lh_null_eq(handle));
    lh_os_system_win_native_t *native = lh_os_system_win_native_from_handle(handle);

    native->min_width = min_width > 0 ? min_width : 0;
    native->min_height = min_height > 0 ? min_height : 0;
}

typedef lh_os_system_win_uint_t(LH_OS_SYSTEM_WIN_CALL *lh_os_system_win_get_dpi_for_window_fn)(
    lh_os_system_win_hwnd_t hwnd);

lh_float_t
lh_os_system_window_get_scale(lh_os_system_window_handle_t handle)
{
    lh_return_if(lh_null_eq(handle), 1.0f);
    lh_os_system_win_hwnd_t hwnd = lh_os_system_win_hwnd_from_handle(handle);
    lh_os_system_win_handle_t user32 = GetModuleHandleA("user32.dll");

    if (lh_null_ne(user32))
    {
        lh_os_system_win_get_dpi_for_window_fn get_dpi =
            lh_cast_reinterpret(lh_os_system_win_get_dpi_for_window_fn,
                                GetProcAddress(user32, "GetDpiForWindow"));
        if (lh_null_ne(lh_ptr_rcast(lh_void, get_dpi)))
        {
            lh_os_system_win_uint_t dpi = get_dpi(hwnd);
            if (dpi > 0U)
            {
                return lh_cast_static(lh_float_t, dpi) / 96.0f;
            }
        }
    }
    lh_os_system_win_handle_t hdc = GetDC(hwnd);
    lh_int_t dpi = 96;

    if (lh_null_ne(hdc))
    {
        dpi = GetDeviceCaps(hdc, LH_OS_SYSTEM_WIN_LOGPIXELSX);
        ReleaseDC(hwnd, hdc);
    }
    return dpi > 0 ? lh_cast_static(lh_float_t, dpi) / 96.0f : 1.0f;
}

lh_void
lh_os_system_window_invalidate(lh_os_system_window_handle_t handle)
{
    lh_return_if(lh_null_eq(handle));
    InvalidateRect(lh_os_system_win_hwnd_from_handle(handle), lh_null, LH_OS_SYSTEM_WIN_FALSE);
}
