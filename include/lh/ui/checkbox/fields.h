/**
 * @file fields.h
 * @brief Members of ::lh_ui_checkbox_t.
 */

#ifndef LH_UI_CHECKBOX_FIELDS_H
#define LH_UI_CHECKBOX_FIELDS_H

/**
 * @def lh_ui_checkbox_fields
 * @brief Bounds, checked/hover/focus flags, optional label font/text, colours,
 *        and change callback with its context.
 *
 * @param rect_type  ::lh_math_rect_t.
 * @param bool_type  ::lh_bool_t.
 * @param font_type  ::lh_font_t.
 * @param str_type   ::lh_str_view_t.
 * @param color_type ::lh_u32_t.
 * @param fn_type    ::lh_ui_checkbox_change_fn.
 * @param ptr_type   ::lh_ptr.
 */
#define lh_ui_checkbox_fields(rect_type, bool_type, font_type, str_type, color_type, fn_type,      \
                              ptr_type)                                                            \
    rect_type rect;                                                                                \
    bool_type checked;                                                                             \
    bool_type hovered;                                                                             \
    bool_type active;                                                                              \
    const font_type *font;                                                                         \
    str_type text;                                                                                 \
    color_type box_color;                                                                          \
    color_type check_color;                                                                        \
    color_type border_color;                                                                       \
    color_type text_color;                                                                         \
    color_type focus_color;                                                                        \
    fn_type *change_fn;                                                                            \
    ptr_type change_context

#endif /* LH_UI_CHECKBOX_FIELDS_H */
