/**
 * @file fields.h
 * @brief Members of ::lh_ui_toggle_t.
 */

#ifndef LH_UI_TOGGLE_FIELDS_H
#define LH_UI_TOGGLE_FIELDS_H

/**
 * @def lh_ui_toggle_fields
 * @brief Bounds, checked/hover/focus flags, colours, corner radius, and change
 *        callback with its context.
 *
 * @param rect_type   ::lh_math_rect_t.
 * @param bool_type   ::lh_bool_t.
 * @param color_type  ::lh_u32_t.
 * @param radius_type ::lh_u16_t.
 * @param fn_type     ::lh_ui_toggle_change_fn.
 * @param ptr_type    ::lh_ptr.
 */
#define lh_ui_toggle_fields(rect_type, bool_type, color_type, radius_type, fn_type, ptr_type)      \
    rect_type rect;                                                                                \
    bool_type checked;                                                                             \
    bool_type hovered;                                                                             \
    bool_type active;                                                                              \
    color_type off_color;                                                                          \
    color_type on_color;                                                                           \
    color_type thumb_color;                                                                        \
    color_type border_color;                                                                       \
    color_type focus_color;                                                                        \
    radius_type corner_radius;                                                                     \
    fn_type *change_fn;                                                                            \
    ptr_type change_context

#endif /* LH_UI_TOGGLE_FIELDS_H */
