/**
 * @file fields.h
 * @brief Members of ::lh_ui_textarea_t.
 */

#ifndef LH_UI_TEXTAREA_FIELDS_H
#define LH_UI_TEXTAREA_FIELDS_H

/**
 * @def lh_ui_textarea_fields
 * @brief Bounds, caller-owned text buffer/capacity/length, cursor & selection
 *        anchor, font, optional clipboard, focus, colours, padding, vertical
 *        scroll offset, and change callback.
 */
#define lh_ui_textarea_fields(rect_type, buf_type, size_type, font_type, clipboard_type,          \
                              bool_type, color_type, pad_type, change_fn_type, ptr_type)           \
    rect_type rect;                                                                                \
    buf_type *buffer;                                                                              \
    size_type capacity;                                                                            \
    size_type length;                                                                              \
    size_type cursor;                                                                              \
    size_type selection_anchor;                                                                    \
    const font_type *font;                                                                         \
    const clipboard_type *clipboard;                                                               \
    bool_type active;                                                                              \
    bool_type dragging;                                                                            \
    color_type bg_color;                                                                           \
    color_type border_color;                                                                       \
    color_type focus_color;                                                                        \
    color_type text_color;                                                                         \
    color_type cursor_color;                                                                       \
    color_type selection_color;                                                                    \
    pad_type padding;                                                                              \
    pad_type scroll_y;                                                                             \
    pad_type wheel_step;                                                                           \
    change_fn_type *change_fn;                                                                     \
    ptr_type change_context

#endif /* LH_UI_TEXTAREA_FIELDS_H */
