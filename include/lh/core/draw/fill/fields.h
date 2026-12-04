/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_fill_t.
 */

#ifndef LH_DRAW_FILL_FIELDS_H
#define LH_DRAW_FILL_FIELDS_H

/**
 * @def lh_draw_fill_fields
 * @brief One placed fill:
 *
 * - `rect` — where it covers, in screen coordinates: placed and cut by the
 *   machine already;
 * - `color` — what it covers with, as the backend behind any converter
 *   takes it.
 *
 * @param rect_type  ::lh_math_rect_t.
 * @param color_type ::lh_u32_t.
 */
#define lh_draw_fill_fields(rect_type, color_type)                                                 \
    rect_type rect;                                                                                \
    color_type color

#endif /* LH_DRAW_FILL_FIELDS_H */
