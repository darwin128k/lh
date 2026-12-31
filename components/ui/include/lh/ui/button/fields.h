/**
 * @file fields.h
 * @brief Members of ::lh_ui_button_t.
 */

#ifndef LH_UI_BUTTON_FIELDS_H
#define LH_UI_BUTTON_FIELDS_H

/**
 * @def lh_ui_button_fields
 * @brief The bounds, the visual state, the four colours, whether the focus
 *        owner has made the button active, and the activate callback with
 *        its context.
 *
 * @param rect_type   ::lh_math_rect_t.
 * @param state_type  ::lh_ui_button_state_t.
 * @param color_type  ::lh_u32_t.
 * @param radius_type ::lh_u16_t.
 * @param bool_type   ::lh_bool_t.
 * @param fn_type     ::lh_ui_button_activate_fn.
 * @param ptr_type    ::lh_ptr.
 */
#define lh_ui_button_fields(rect_type, state_type, color_type, radius_type, bool_type, fn_type,    \
                            ptr_type)                                                              \
    rect_type rect;                                                                                \
    state_type state;                                                                              \
    color_type idle_color;                                                                         \
    color_type hover_color;                                                                        \
    color_type pressed_color;                                                                      \
    color_type focus_color;                                                                        \
    radius_type corner_radius;                                                                     \
    bool_type active;                                                                              \
    fn_type *activate_fn;                                                                          \
    ptr_type activate_context

#endif /* LH_UI_BUTTON_FIELDS_H */
