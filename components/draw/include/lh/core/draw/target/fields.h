/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_target_t.
 */

#ifndef LH_DRAW_TARGET_FIELDS_H
#define LH_DRAW_TARGET_FIELDS_H

/**
 * @def lh_draw_target_fields
 * @brief One pixel buffer in memory:
 *
 * - `pixels` — the first byte of the top row, not owned;
 * - `size` — width and height in pixels;
 * - `stride` — bytes from one row to the next, at least width times
 *   ::LH_DRAW_COLOR_PACKED_SIZE.
 *
 * @param byte_type ::lh_byte_t.
 * @param size_type ::lh_math_size_t.
 * @param step_type ::lh_usize_t.
 */
#define lh_draw_target_fields(byte_type, size_type, step_type)                                     \
    byte_type *pixels;                                                                             \
    size_type size;                                                                                \
    step_type stride

#endif /* LH_DRAW_TARGET_FIELDS_H */
