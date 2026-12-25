/**
 * @file fields.h
 * @brief Members of ::lh_ui_textbox_t.
 */

#ifndef LH_UI_TEXTBOX_FIELDS_H
#define LH_UI_TEXTBOX_FIELDS_H

/**
 * @def lh_ui_textbox_fields
 * @brief Bounds, caller-owned text buffer/capacity/length/cursor, font, focus,
 *        colours, padding, and change/submit callbacks.
 *
 * @param rect_type      ::lh_math_rect_t.
 * @param buf_type       ::lh_char_t.
 * @param size_type      ::lh_usize_t.
 * @param font_type      ::lh_font_t.
 * @param bool_type      ::lh_bool_t.
 * @param color_type     ::lh_u32_t.
 * @param pad_type       ::lh_math_scalar_t.
 * @param change_fn_type ::lh_ui_textbox_change_fn.
 * @param submit_fn_type ::lh_ui_textbox_submit_fn.
 * @param ptr_type       ::lh_ptr.
 */
#define lh_ui_textbox_fields(rect_type, buf_type, size_type, font_type, bool_type, color_type,     \
                             pad_type, change_fn_type, submit_fn_type, ptr_type)                   \
    rect_type rect;                                                                                \
    buf_type *buffer;                                                                              \
    size_type capacity;                                                                            \
    size_type length;                                                                              \
    size_type cursor;                                                                              \
    const font_type *font;                                                                         \
    bool_type active;                                                                              \
    color_type bg_color;                                                                           \
    color_type border_color;                                                                       \
    color_type focus_color;                                                                        \
    color_type text_color;                                                                         \
    color_type cursor_color;                                                                       \
    pad_type padding;                                                                              \
    pad_type scroll_x;                                                                             \
    change_fn_type *change_fn;                                                                     \
    ptr_type change_context;                                                                       \
    submit_fn_type *submit_fn;                                                                     \
    ptr_type submit_context

#endif /* LH_UI_TEXTBOX_FIELDS_H */
