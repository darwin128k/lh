/**
 * @file fields.h
 * @brief Members of ::lh_ui_radio_t.
 */

#ifndef LH_UI_RADIO_FIELDS_H
#define LH_UI_RADIO_FIELDS_H

/**
 * @def lh_ui_radio_fields
 * @brief Bounds, caller-owned option labels, selected index, row height, font,
 *        focus flag, colours, and change callback with its context.
 *
 * @param rect_type   ::lh_math_rect_t.
 * @param str_type    ::lh_str_view_t.
 * @param size_type   ::lh_usize_t.
 * @param sindex_type ::lh_sindex_t.
 * @param scalar_type ::lh_math_scalar_t.
 * @param font_type   ::lh_font_t.
 * @param bool_type   ::lh_bool_t.
 * @param color_type  ::lh_u32_t.
 * @param fn_type     ::lh_ui_radio_change_fn.
 * @param ptr_type    ::lh_ptr.
 */
#define lh_ui_radio_fields(rect_type, str_type, size_type, sindex_type, scalar_type, font_type,    \
                           bool_type, color_type, fn_type, ptr_type)                               \
    rect_type rect;                                                                                \
    const str_type *items;                                                                         \
    size_type count;                                                                               \
    sindex_type selected;                                                                          \
    scalar_type row_height;                                                                        \
    const font_type *font;                                                                         \
    bool_type active;                                                                              \
    color_type circle_color;                                                                       \
    color_type dot_color;                                                                          \
    color_type text_color;                                                                         \
    color_type focus_color;                                                                        \
    fn_type *change_fn;                                                                            \
    ptr_type change_context

#endif /* LH_UI_RADIO_FIELDS_H */
