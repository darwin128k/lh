/**
 * @file fields.h
 * @brief Members of ::lh_ui_slider_t.
 */

#ifndef LH_UI_SLIDER_FIELDS_H
#define LH_UI_SLIDER_FIELDS_H

/**
 * @def lh_ui_slider_fields
 * @brief Bounds, integer range/value/step, interaction flags, colours, and
 *        change callback with its context.
 *
 * @param rect_type  ::lh_math_rect_t.
 * @param value_type ::lh_s32_t.
 * @param bool_type  ::lh_bool_t.
 * @param color_type ::lh_u32_t.
 * @param fn_type    ::lh_ui_slider_change_fn.
 * @param ptr_type   ::lh_ptr.
 */
#define lh_ui_slider_fields(rect_type, value_type, bool_type, color_type, fn_type, ptr_type)       \
    rect_type rect;                                                                                \
    value_type min_value;                                                                          \
    value_type max_value;                                                                          \
    value_type value;                                                                              \
    value_type step;                                                                               \
    bool_type dragging;                                                                            \
    bool_type active;                                                                              \
    color_type track_color;                                                                        \
    color_type fill_color;                                                                         \
    color_type thumb_color;                                                                        \
    color_type focus_color;                                                                        \
    fn_type *change_fn;                                                                            \
    ptr_type change_context

#endif /* LH_UI_SLIDER_FIELDS_H */
