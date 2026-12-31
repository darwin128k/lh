/**
 * @file fields.h
 * @brief Members of ::lh_ui_tabs_t.
 */

#ifndef LH_UI_TABS_FIELDS_H
#define LH_UI_TABS_FIELDS_H

/**
 * @def lh_ui_tabs_fields
 * @brief Bounds, caller-owned tab titles and page widgets, selection/hover
 *        indices, header height, font, focus, colours, and change callback.
 *
 * @param rect_type   ::lh_math_rect_t.
 * @param str_type    ::lh_str_view_t.
 * @param widget_type ::lh_ui_widget_t.
 * @param font_type   ::lh_font_t.
 * @param size_type   ::lh_usize_t.
 * @param sindex_type ::lh_sindex_t.
 * @param scalar_type ::lh_math_scalar_t.
 * @param bool_type   ::lh_bool_t.
 * @param color_type  ::lh_u32_t.
 * @param fn_type     ::lh_ui_tabs_change_fn.
 * @param ptr_type    ::lh_ptr.
 */
#define lh_ui_tabs_fields(rect_type, str_type, widget_type, font_type, size_type, sindex_type,     \
                          scalar_type, bool_type, color_type, fn_type, ptr_type)                   \
    rect_type rect;                                                                                \
    const str_type *titles;                                                                        \
    widget_type *const *pages;                                                                     \
    size_type count;                                                                               \
    sindex_type active_tab;                                                                        \
    sindex_type hovered_tab;                                                                       \
    scalar_type tab_height;                                                                        \
    const font_type *font;                                                                         \
    bool_type active;                                                                              \
    color_type bar_color;                                                                          \
    color_type tab_color;                                                                          \
    color_type active_tab_color;                                                                   \
    color_type indicator_color;                                                                    \
    color_type text_color;                                                                         \
    fn_type *change_fn;                                                                            \
    ptr_type change_context

#endif /* LH_UI_TABS_FIELDS_H */
