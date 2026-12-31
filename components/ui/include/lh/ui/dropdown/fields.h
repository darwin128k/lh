/**
 * @file fields.h
 * @brief Members of ::lh_ui_dropdown_t.
 */

#ifndef LH_UI_DROPDOWN_FIELDS_H
#define LH_UI_DROPDOWN_FIELDS_H

/**
 * @def lh_ui_dropdown_fields
 * @brief Header bounds, caller-owned option views, selection/hover/open/focus
 *        state, popup row height, font, colours, and change callback.
 *
 * @param rect_type   ::lh_math_rect_t.
 * @param str_type    ::lh_str_view_t.
 * @param size_type   ::lh_usize_t.
 * @param sindex_type ::lh_sindex_t.
 * @param scalar_type ::lh_math_scalar_t.
 * @param bool_type   ::lh_bool_t.
 * @param font_type   ::lh_font_t.
 * @param color_type  ::lh_u32_t.
 * @param fn_type     ::lh_ui_dropdown_change_fn.
 * @param ptr_type    ::lh_ptr.
 */
#define lh_ui_dropdown_fields(rect_type, str_type, size_type, sindex_type, scalar_type, bool_type, \
                              font_type, color_type, fn_type, ptr_type)                            \
    rect_type rect;                                                                                \
    const str_type *items;                                                                         \
    size_type count;                                                                               \
    sindex_type selected;                                                                          \
    sindex_type hovered;                                                                           \
    scalar_type row_height;                                                                        \
    bool_type open;                                                                                \
    bool_type active;                                                                              \
    const font_type *font;                                                                         \
    color_type bg_color;                                                                           \
    color_type popup_color;                                                                        \
    color_type hover_color;                                                                        \
    color_type selected_color;                                                                     \
    color_type border_color;                                                                       \
    color_type text_color;                                                                         \
    color_type focus_color;                                                                        \
    fn_type *change_fn;                                                                            \
    ptr_type change_context

#endif /* LH_UI_DROPDOWN_FIELDS_H */
