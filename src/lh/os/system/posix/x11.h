/**
 * @file x11.h
 * @brief Backend-private: the part of libX11 the Linux window backend uses,
 *        declared by us instead of `<X11/Xlib.h>`.
 *
 * Same rules as ws2_32.h / user32.h on Windows: only what is called,
 * `lh`-prefixed types and constants, Xlib's own function and member names.
 * Xlib is an old ABI and its layouts are frozen, but they are **layouts**:
 * a structure Xlib writes into has to be the size Xlib thinks it is, field for
 * field. The previous version of this file declared `XEvent` as a type and five
 * small structs, and `XNextEvent` writes 192 bytes into whatever it is given —
 * so every event wrote past the end of the one it was read into. Every
 * structure here is therefore the whole of Xlib's, in Xlib's order, and the
 * event is padded to Xlib's 24 longs.
 *
 * libX11 is **not linked**: ::lh_os_system_posix_x11_load opens `libX11.so.6`
 * the first time a window is opened, and a program that never opens one never
 * needs it. The same library serves a Modbus poller on a headless server and a
 * device tool on a desktop; linking X11 in would make the first one fail to
 * start on the machine it is for.
 */

#ifndef LH_SRC_OS_SYSTEM_POSIX_X11_H
#define LH_SRC_OS_SYSTEM_POSIX_X11_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/bit/ops.h>
#include <lh/core/numeric/types.h>
#include <lh/core/void.h>

/** @brief `XID`: every server resource (`Window`, `Atom`, `Pixmap`, ...). */
typedef unsigned long lh_os_system_posix_xid_t;

/** @brief `Display`: only ever a pointer. */
typedef struct lh_os_system_posix_display lh_os_system_posix_display_t;
/** @brief `Visual`: only ever a pointer. */
typedef struct lh_os_system_posix_visual lh_os_system_posix_visual_t;
/** @brief `XErrorEvent`: only ever a pointer, and never read. */
typedef struct lh_os_system_posix_xerror_event lh_os_system_posix_xerror_event_t;

#include <lh/os/system/posix/x11/xany_event/fields.h>
#include <lh/os/system/posix/x11/xbutton_event/fields.h>
#include <lh/os/system/posix/x11/xclient_message_event/fields.h>
#include <lh/os/system/posix/x11/xconfigure_event/fields.h>
#include <lh/os/system/posix/x11/xcrossing_event/fields.h>
#include <lh/os/system/posix/x11/xfocus_change_event/fields.h>
#include <lh/os/system/posix/x11/xkey_event/fields.h>
#include <lh/os/system/posix/x11/xmotion_event/fields.h>
#include <lh/os/system/posix/x11/xproperty_event/fields.h>
#include <lh/os/system/posix/x11/xrectangle/fields.h>
#include <lh/os/system/posix/x11/xset_window_attributes/fields.h>
#include <lh/os/system/posix/x11/xsize_hints/fields.h>
#include <lh/os/system/posix/x11/xvisual_info/fields.h>

/** @brief `XAnyEvent`. */
struct lh_os_system_posix_xany_event
{
    /** Members: ::lh_os_system_posix_xany_event_fields. */
    lh_os_system_posix_xany_event_fields;
};
/** @copybrief lh_os_system_posix_xany_event */
typedef struct lh_os_system_posix_xany_event lh_os_system_posix_xany_event_t;

/** @brief `XKeyEvent`. */
struct lh_os_system_posix_xkey_event
{
    /** Members: ::lh_os_system_posix_xkey_event_fields. */
    lh_os_system_posix_xkey_event_fields;
};
/** @copybrief lh_os_system_posix_xkey_event */
typedef struct lh_os_system_posix_xkey_event lh_os_system_posix_xkey_event_t;

/** @brief `XButtonEvent`. */
struct lh_os_system_posix_xbutton_event
{
    /** Members: ::lh_os_system_posix_xbutton_event_fields. */
    lh_os_system_posix_xbutton_event_fields;
};
/** @copybrief lh_os_system_posix_xbutton_event */
typedef struct lh_os_system_posix_xbutton_event lh_os_system_posix_xbutton_event_t;

/** @brief `XMotionEvent`. */
struct lh_os_system_posix_xmotion_event
{
    /** Members: ::lh_os_system_posix_xmotion_event_fields. */
    lh_os_system_posix_xmotion_event_fields;
};
/** @copybrief lh_os_system_posix_xmotion_event */
typedef struct lh_os_system_posix_xmotion_event lh_os_system_posix_xmotion_event_t;

/** @brief `XCrossingEvent`. */
struct lh_os_system_posix_xcrossing_event
{
    /** Members: ::lh_os_system_posix_xcrossing_event_fields. */
    lh_os_system_posix_xcrossing_event_fields;
};
/** @copybrief lh_os_system_posix_xcrossing_event */
typedef struct lh_os_system_posix_xcrossing_event lh_os_system_posix_xcrossing_event_t;

/** @brief `XFocusChangeEvent`. */
struct lh_os_system_posix_xfocus_change_event
{
    /** Members: ::lh_os_system_posix_xfocus_change_event_fields. */
    lh_os_system_posix_xfocus_change_event_fields;
};
/** @copybrief lh_os_system_posix_xfocus_change_event */
typedef struct lh_os_system_posix_xfocus_change_event lh_os_system_posix_xfocus_change_event_t;

/** @brief `XConfigureEvent`. */
struct lh_os_system_posix_xconfigure_event
{
    /** Members: ::lh_os_system_posix_xconfigure_event_fields. */
    lh_os_system_posix_xconfigure_event_fields;
};
/** @copybrief lh_os_system_posix_xconfigure_event */
typedef struct lh_os_system_posix_xconfigure_event lh_os_system_posix_xconfigure_event_t;

/** @brief `XClientMessageEvent`. */
struct lh_os_system_posix_xclient_message_event
{
    /** Members: ::lh_os_system_posix_xclient_message_event_fields. */
    lh_os_system_posix_xclient_message_event_fields;
};
/** @copybrief lh_os_system_posix_xclient_message_event */
typedef struct lh_os_system_posix_xclient_message_event lh_os_system_posix_xclient_message_event_t;

/** @brief `XPropertyEvent`. */
struct lh_os_system_posix_xproperty_event
{
    /** Members: ::lh_os_system_posix_xproperty_event_fields. */
    lh_os_system_posix_xproperty_event_fields;
};
/** @copybrief lh_os_system_posix_xproperty_event */
typedef struct lh_os_system_posix_xproperty_event lh_os_system_posix_xproperty_event_t;

/**
 * @brief `XEvent`: every event Xlib can deliver, padded to its 24 longs.
 *
 * The pad is the point. `XNextEvent` copies a whole `XEvent` whatever the event
 * is, so this union has to be at least that big even though only the members
 * below are ever read.
 */
union lh_os_system_posix_xevent
{
    int type;                                          /**< which event; selects the member */
    lh_os_system_posix_xany_event_t any;               /**< what every event starts with */
    lh_os_system_posix_xkey_event_t key;               /**< `KeyPress` / `KeyRelease` */
    lh_os_system_posix_xbutton_event_t button;         /**< `ButtonPress` / `ButtonRelease` */
    lh_os_system_posix_xmotion_event_t motion;         /**< `MotionNotify` */
    lh_os_system_posix_xcrossing_event_t crossing;     /**< `EnterNotify` / `LeaveNotify` */
    lh_os_system_posix_xfocus_change_event_t focus;    /**< `FocusIn` / `FocusOut` */
    lh_os_system_posix_xconfigure_event_t configure;   /**< `ConfigureNotify` */
    lh_os_system_posix_xclient_message_event_t client; /**< `ClientMessage` */
    lh_os_system_posix_xproperty_event_t property;     /**< `PropertyNotify` */
    long pad[24];                                      /**< Xlib's full `XEvent` size */
};
/** @copybrief lh_os_system_posix_xevent */
typedef union lh_os_system_posix_xevent lh_os_system_posix_xevent_t;

/** @brief `XSetWindowAttributes`. */
struct lh_os_system_posix_xset_window_attributes
{
    /** Members: ::lh_os_system_posix_xset_window_attributes_fields. */
    lh_os_system_posix_xset_window_attributes_fields;
};
/** @copybrief lh_os_system_posix_xset_window_attributes */
typedef struct lh_os_system_posix_xset_window_attributes
    lh_os_system_posix_xset_window_attributes_t;

/** @brief `XImage`: client-side image header passed to `XInitImage` / `XPutImage`. */
struct lh_os_system_posix_ximage_funcs
{
    void *(*create_image)(void);
    int (*destroy_image)(void *);
    unsigned long (*get_pixel)(void *, int, int);
    int (*put_pixel)(void *, int, int, unsigned long);
    void *(*sub_image)(void *, int, int, unsigned int, unsigned int);
    int (*add_pixel)(void *, long);
};

struct lh_os_system_posix_ximage
{
    int width;
    int height;
    int xoffset;
    int format;
    char *data;
    int byte_order;
    int bitmap_unit;
    int bitmap_bit_order;
    int bitmap_pad;
    int depth;
    int bytes_per_line;
    int bits_per_pixel;
    unsigned long red_mask;
    unsigned long green_mask;
    unsigned long blue_mask;
    void *obdata;
    struct lh_os_system_posix_ximage_funcs f;
};
typedef struct lh_os_system_posix_ximage lh_os_system_posix_ximage_t;

/** @brief `XVisualInfo`: how the pixels of a window are read. */
struct lh_os_system_posix_xvisual_info
{
    /** Members: ::lh_os_system_posix_xvisual_info_fields. */
    lh_os_system_posix_xvisual_info_fields;
};
/** @copybrief lh_os_system_posix_xvisual_info */
typedef struct lh_os_system_posix_xvisual_info lh_os_system_posix_xvisual_info_t;

/** @brief `XSizeHints`. */
struct lh_os_system_posix_xsize_hints
{
    /** Members: ::lh_os_system_posix_xsize_hints_fields. */
    lh_os_system_posix_xsize_hints_fields;
};
/** @copybrief lh_os_system_posix_xsize_hints */
typedef struct lh_os_system_posix_xsize_hints lh_os_system_posix_xsize_hints_t;

/** @brief `XRectangle`. */
struct lh_os_system_posix_xrectangle
{
    /** Members: ::lh_os_system_posix_xrectangle_fields. */
    lh_os_system_posix_xrectangle_fields;
};
/** @copybrief lh_os_system_posix_xrectangle */
typedef struct lh_os_system_posix_xrectangle lh_os_system_posix_xrectangle_t;

/* -- Constants (X.h, Xutil.h, keysymdef.h) --------------------------------- */

/** `None`: no resource. */
#define LH_OS_SYSTEM_POSIX_X_NONE 0UL
/** `CurrentTime`: the server's time when the request is processed. */
#define LH_OS_SYSTEM_POSIX_X_CURRENT_TIME 0UL

/** @{ */
/** Event types. */
#define LH_OS_SYSTEM_POSIX_X_KEY_PRESS 2
#define LH_OS_SYSTEM_POSIX_X_KEY_RELEASE 3
#define LH_OS_SYSTEM_POSIX_X_BUTTON_PRESS 4
#define LH_OS_SYSTEM_POSIX_X_BUTTON_RELEASE 5
#define LH_OS_SYSTEM_POSIX_X_MOTION_NOTIFY 6
#define LH_OS_SYSTEM_POSIX_X_ENTER_NOTIFY 7
#define LH_OS_SYSTEM_POSIX_X_LEAVE_NOTIFY 8
#define LH_OS_SYSTEM_POSIX_X_FOCUS_IN 9
#define LH_OS_SYSTEM_POSIX_X_FOCUS_OUT 10
#define LH_OS_SYSTEM_POSIX_X_MAP_NOTIFY 19
#define LH_OS_SYSTEM_POSIX_X_CONFIGURE_NOTIFY 22
#define LH_OS_SYSTEM_POSIX_X_PROPERTY_NOTIFY 28
#define LH_OS_SYSTEM_POSIX_X_CLIENT_MESSAGE 33
/** @} */

/** @{ */
/** Event masks. */
#define LH_OS_SYSTEM_POSIX_X_KEY_PRESS_MASK lh_bit_shl(1L, 0)
#define LH_OS_SYSTEM_POSIX_X_KEY_RELEASE_MASK lh_bit_shl(1L, 1)
#define LH_OS_SYSTEM_POSIX_X_BUTTON_PRESS_MASK lh_bit_shl(1L, 2)
#define LH_OS_SYSTEM_POSIX_X_BUTTON_RELEASE_MASK lh_bit_shl(1L, 3)
#define LH_OS_SYSTEM_POSIX_X_ENTER_WINDOW_MASK lh_bit_shl(1L, 4)
#define LH_OS_SYSTEM_POSIX_X_LEAVE_WINDOW_MASK lh_bit_shl(1L, 5)
#define LH_OS_SYSTEM_POSIX_X_POINTER_MOTION_MASK lh_bit_shl(1L, 6)
#define LH_OS_SYSTEM_POSIX_X_STRUCTURE_NOTIFY_MASK lh_bit_shl(1L, 17)
#define LH_OS_SYSTEM_POSIX_X_SUBSTRUCTURE_NOTIFY_MASK lh_bit_shl(1L, 19)
#define LH_OS_SYSTEM_POSIX_X_SUBSTRUCTURE_REDIRECT_MASK lh_bit_shl(1L, 20)
#define LH_OS_SYSTEM_POSIX_X_FOCUS_CHANGE_MASK lh_bit_shl(1L, 21)
#define LH_OS_SYSTEM_POSIX_X_PROPERTY_CHANGE_MASK lh_bit_shl(1L, 22)
/** @} */

/** @{ */
/** Modifier and button state, the `state` of a key, button or motion event: what was
   held just before it. `Mod1` is Alt, `Mod2` Num Lock and `Mod4` Super on every
   keymap a desktop ships with. */
#define LH_OS_SYSTEM_POSIX_X_SHIFT_MASK lh_bit_mask(0)
#define LH_OS_SYSTEM_POSIX_X_LOCK_MASK lh_bit_mask(1)
#define LH_OS_SYSTEM_POSIX_X_CONTROL_MASK lh_bit_mask(2)
#define LH_OS_SYSTEM_POSIX_X_MOD1_MASK lh_bit_mask(3)
#define LH_OS_SYSTEM_POSIX_X_MOD2_MASK lh_bit_mask(4)
#define LH_OS_SYSTEM_POSIX_X_MOD4_MASK lh_bit_mask(6)
#define LH_OS_SYSTEM_POSIX_X_BUTTON1_MASK lh_bit_mask(8)
#define LH_OS_SYSTEM_POSIX_X_BUTTON2_MASK lh_bit_mask(9)
#define LH_OS_SYSTEM_POSIX_X_BUTTON3_MASK lh_bit_mask(10)
/** @} */

/** `EnterNotify` / `LeaveNotify` mode: the pointer itself moved, and not a grab. */
#define LH_OS_SYSTEM_POSIX_X_NOTIFY_NORMAL 0

/** @{ */
/** `FocusIn` / `FocusOut` modes: the focus moving because of a keyboard grab, which
   is not the window losing it. */
#define LH_OS_SYSTEM_POSIX_X_NOTIFY_GRAB 1
#define LH_OS_SYSTEM_POSIX_X_NOTIFY_UNGRAB 2
/** `FocusIn` / `FocusOut` detail: about the window under the pointer, not this one. */
#define LH_OS_SYSTEM_POSIX_X_NOTIFY_POINTER 5
/** @} */

/** @{ */
/** XCreateWindow: class, and the value-mask bits for the attributes set. */
#define LH_OS_SYSTEM_POSIX_X_INPUT_OUTPUT 1U
#define LH_OS_SYSTEM_POSIX_X_COPY_FROM_PARENT 0
#define LH_OS_SYSTEM_POSIX_X_CW_BACK_PIXMAP lh_bit_shl(1UL, 0)
#define LH_OS_SYSTEM_POSIX_X_CW_BORDER_PIXEL lh_bit_shl(1UL, 3)
#define LH_OS_SYSTEM_POSIX_X_CW_BIT_GRAVITY lh_bit_shl(1UL, 4)
#define LH_OS_SYSTEM_POSIX_X_CW_EVENT_MASK lh_bit_shl(1UL, 11)
#define LH_OS_SYSTEM_POSIX_X_CW_COLORMAP lh_bit_shl(1UL, 13)
#define LH_OS_SYSTEM_POSIX_X_NORTH_WEST_GRAVITY 1
/** @} */

/** @{ */
/** Visuals: the class of one that has colours in its pixels and not in a palette, and
   the colormap that such a one is given, with nothing in it. */
#define LH_OS_SYSTEM_POSIX_X_TRUE_COLOR 4
#define LH_OS_SYSTEM_POSIX_X_ALLOC_NONE 0
/** @} */

/** @{ */
/** Properties. */
#define LH_OS_SYSTEM_POSIX_X_PROP_MODE_REPLACE 0
#define LH_OS_SYSTEM_POSIX_X_SUCCESS 0
#define LH_OS_SYSTEM_POSIX_X_XA_ATOM 4UL
#define LH_OS_SYSTEM_POSIX_X_XA_CARDINAL 6UL
/** @} */

/** XEventsQueued modes. */
#define LH_OS_SYSTEM_POSIX_X_QUEUED_AFTER_READING 1

/** @{ */
/** XSizeHints flags. */
#define LH_OS_SYSTEM_POSIX_X_US_POSITION lh_bit_shl(1L, 0)
#define LH_OS_SYSTEM_POSIX_X_P_POSITION lh_bit_shl(1L, 2)
#define LH_OS_SYSTEM_POSIX_X_P_MIN_SIZE lh_bit_shl(1L, 4)
/** @} */

/** @{ */
/** Standard cursor font glyphs (`X11/cursorfont.h`). */
#define LH_OS_SYSTEM_POSIX_XC_HAND2 60U
#define LH_OS_SYSTEM_POSIX_XC_LEFT_PTR 68U
#define LH_OS_SYSTEM_POSIX_XC_SB_H_DOUBLE_ARROW 108U
#define LH_OS_SYSTEM_POSIX_XC_SB_V_DOUBLE_ARROW 116U
#define LH_OS_SYSTEM_POSIX_XC_WATCH 150U
#define LH_OS_SYSTEM_POSIX_XC_XTERM 152U
/** @} */

/** @{ */
/** Pointer buttons. 4 and 5 are the vertical wheel, 6 and 7 the horizontal one, 8 and
   9 the side buttons. */
#define LH_OS_SYSTEM_POSIX_X_BUTTON_LEFT 1U
#define LH_OS_SYSTEM_POSIX_X_BUTTON_MIDDLE 2U
#define LH_OS_SYSTEM_POSIX_X_BUTTON_RIGHT 3U
#define LH_OS_SYSTEM_POSIX_X_BUTTON_WHEEL_UP 4U
#define LH_OS_SYSTEM_POSIX_X_BUTTON_WHEEL_DOWN 5U
#define LH_OS_SYSTEM_POSIX_X_BUTTON_WHEEL_LEFT 6U
#define LH_OS_SYSTEM_POSIX_X_BUTTON_WHEEL_RIGHT 7U
#define LH_OS_SYSTEM_POSIX_X_BUTTON_BACK 8U
#define LH_OS_SYSTEM_POSIX_X_BUTTON_FORWARD 9U
/** @} */

/** XImage format and byte order. */
#define LH_OS_SYSTEM_POSIX_X_LSB_FIRST 0
#define LH_OS_SYSTEM_POSIX_X_Z_PIXMAP 2

/** @{ */
/** SHAPE (shape.h): the bounding shape, replaced, rectangles in no promised order. */
#define LH_OS_SYSTEM_POSIX_X_SHAPE_BOUNDING 0
#define LH_OS_SYSTEM_POSIX_X_SHAPE_SET 0
#define LH_OS_SYSTEM_POSIX_X_SHAPE_UNSORTED 0
/** @} */

/* -- The library ----------------------------------------------------------- */

#include <lh/os/system/posix/x11/fields.h>

/**
 * @brief libX11, opened at run time: one function pointer per call the backend
 *        makes, named as Xlib names them.
 */
struct lh_os_system_posix_x11
{
    /** Members: ::lh_os_system_posix_x11_fields. */
    lh_os_system_posix_x11_fields;
};
/** @copybrief lh_os_system_posix_x11 */
typedef struct lh_os_system_posix_x11 lh_os_system_posix_x11_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief libX11, loaded on the first call and kept for the life of the process.
 *
 * @return The functions, or `lh_null` when there is no libX11 on this machine or
 *         it lacks one of them — a machine without X has no windows, which is a
 *         window that does not open, not a program that does not start.
 */
const lh_os_system_posix_x11_t *
lh_os_system_posix_x11_load(void);

LH_COMPILER_EXTERN_C_END

#include <lh/os/system/posix/x11/xext/fields.h>

/**
 * @brief libXext, opened at run time: SHAPE.
 */
struct lh_os_system_posix_xext
{
    /** Members: ::lh_os_system_posix_xext_fields. */
    lh_os_system_posix_xext_fields;
};
/** @copybrief lh_os_system_posix_xext */
typedef struct lh_os_system_posix_xext lh_os_system_posix_xext_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief libXext, loaded on the first call and kept.
 *
 * @return The functions, or `lh_null` when there is no libXext. A window is
 *         better with SHAPE and works without it: its corners stay square.
 */
const lh_os_system_posix_xext_t *
lh_os_system_posix_xext_load(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_POSIX_X11_H */
