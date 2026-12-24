/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_damage_t.
 */

#ifndef LH_DRAW_DAMAGE_FIELDS_H
#define LH_DRAW_DAMAGE_FIELDS_H

/**
 * @def lh_draw_damage_fields
 * @brief Non-owning damage journal over a caller-supplied rectangle array:
 *
 * - `rects`    — caller-owned array of damaged rectangles;
 * - `capacity` — maximum number of rectangles `rects` can hold;
 * - `count`    — current number of rectangles in `rects`;
 * - `bounds`   — frame bounds; rectangles are clipped to it and collapsing
 *                turns the journal into this single rectangle.
 *
 * @param rect_type ::lh_math_rect_t.
 * @param size_type ::lh_usize_t.
 */
#define lh_draw_damage_fields(rect_type, size_type)                                                \
    rect_type *rects;                                                                              \
    size_type capacity;                                                                            \
    size_type count;                                                                               \
    rect_type bounds

#endif /* LH_DRAW_DAMAGE_FIELDS_H */
