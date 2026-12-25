/**
 * @file fields.h
 * @brief Members of ::lh_ui_spinbox_t.
 */

#ifndef LH_UI_SPINBOX_FIELDS_H
#define LH_UI_SPINBOX_FIELDS_H

/**
 * @def lh_ui_spinbox_fields
 * @brief Bounds, integer range/value/step, font, focus flag, colours, and
 *        change callback with its context.
 *
 * @param rect_type  ::lh_math_rect_t.
 * @param val_type   ::lh_s32_t.
 * @param font_type  ::lh_font_t.
 * @param bool_type  ::lh_bool_t.
 * @param color_type ::lh_u32_t.
 * @param fn_type    ::lh_ui_spinbox_change_fn.
 * @param ptr_type   ::lh_ptr.
 */
#define lh_ui_spinbox_fields(rect_type, val_type, font_type, bool_type, color_type, fn_type,       \
                             ptr_type)                                                             \
    rect_type rect;                                                                                \
    val_type min_value;                                                                            \
    val_type max_value;                                                                            \
    val_type value;                                                                                \
    val_type step;                                                                                 \
    const font_type *font;                                                                         \
    bool_type active;                                                                              \
    color_type bg_color;                                                                           \
    color_type btn_color;                                                                          \
    color_type border_color;                                                                       \
    color_type text_color;                                                                         \
    color_type focus_color;                                                                        \
    fn_type *change_fn;                                                                            \
    ptr_type change_context

#endif /* LH_UI_SPINBOX_FIELDS_H */
