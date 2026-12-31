/**
 * @file fields.h
 * @brief Members of ::lh_ui_progress_t.
 */

#ifndef LH_UI_PROGRESS_FIELDS_H
#define LH_UI_PROGRESS_FIELDS_H

/**
 * @def lh_ui_progress_fields
 * @brief Bounds, integer range and value, track/fill/border colours, and
 *        corner radius.
 *
 * @param rect_type   ::lh_math_rect_t.
 * @param value_type  ::lh_s32_t.
 * @param color_type  ::lh_u32_t.
 * @param radius_type ::lh_u16_t.
 */
#define lh_ui_progress_fields(rect_type, value_type, color_type, radius_type)                      \
    rect_type rect;                                                                                \
    value_type min_value;                                                                          \
    value_type max_value;                                                                          \
    value_type value;                                                                              \
    color_type track_color;                                                                        \
    color_type fill_color;                                                                         \
    color_type border_color;                                                                       \
    radius_type corner_radius

#endif /* LH_UI_PROGRESS_FIELDS_H */
