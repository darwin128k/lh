/**
 * @file fields.h
 * @brief Members of ::lh_ui_panel_t.
 */

#ifndef LH_UI_PANEL_FIELDS_H
#define LH_UI_PANEL_FIELDS_H

/**
 * @def lh_ui_panel_fields
 * @brief Bounds, background and border appearance, inner padding, and optional
 *        non-owning child widget.
 *
 * @param rect_type   ::lh_math_rect_t.
 * @param color_type  ::lh_u32_t.
 * @param width_type  ::lh_u16_t.
 * @param radius_type ::lh_u16_t.
 * @param pad_type    ::lh_math_scalar_t.
 * @param widget_type ::lh_ui_widget_t.
 */
#define lh_ui_panel_fields(rect_type, color_type, width_type, radius_type, pad_type, widget_type)  \
    rect_type rect;                                                                                \
    color_type bg_color;                                                                           \
    color_type border_color;                                                                       \
    width_type border_width;                                                                       \
    radius_type corner_radius;                                                                     \
    pad_type padding;                                                                              \
    widget_type *child

#endif /* LH_UI_PANEL_FIELDS_H */
