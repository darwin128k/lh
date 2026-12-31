/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_mask_t.
 */

#ifndef LH_DRAW_MASK_FIELDS_H
#define LH_DRAW_MASK_FIELDS_H

/**
 * @def lh_draw_mask_fields
 * @brief One non-owning 8-bit coverage mask:
 *
 * - `pixels` — top-down rows of one-byte coverage values (`0..255`);
 * - `width` and `height` — dimensions in pixels;
 * - `stride` — bytes from one row to the next.
 *
 * @param pixels_type `const lh_byte_t *`.
 * @param width_type  ::lh_u32_t.
 * @param height_type ::lh_u32_t.
 * @param stride_type ::lh_usize_t.
 */
#define lh_draw_mask_fields(pixels_type, width_type, height_type, stride_type)                     \
    pixels_type pixels;                                                                            \
    width_type width;                                                                              \
    height_type height;                                                                            \
    stride_type stride

#endif /* LH_DRAW_MASK_FIELDS_H */
