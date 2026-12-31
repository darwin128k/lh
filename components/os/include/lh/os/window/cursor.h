/**
 * @file cursor.h
 * @brief Standard pointer cursor shapes: ::lh_os_window_cursor_t.
 */

#ifndef LH_OS_WINDOW_CURSOR_H
#define LH_OS_WINDOW_CURSOR_H

/**
 * @enum lh_os_window_cursor
 * @brief Pointer cursor shape shown over a window's client area.
 *
 * ::lh_os_window_set_cursor asks the window backend to display one of these
 * system-standard shapes.
 */
typedef enum lh_os_window_cursor
{
    /** Standard arrow pointer. The default. */
    lh_os_window_cursor_default = 0,
    /** Vertical text I-beam for editable or selectable text. */
    lh_os_window_cursor_text = 1,
    /** Pointing hand for links and interactive controls. */
    lh_os_window_cursor_pointer = 2,
    /** Vertical double-headed resize arrow (north-south). */
    lh_os_window_cursor_resize_ns = 3,
    /** Horizontal double-headed resize arrow (east-west). */
    lh_os_window_cursor_resize_ew = 4,
    /** Busy / wait indicator. */
    lh_os_window_cursor_wait = 5
} lh_os_window_cursor_t; /**< Standard pointer cursor shape. */

#endif /* LH_OS_WINDOW_CURSOR_H */
