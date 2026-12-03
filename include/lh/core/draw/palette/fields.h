/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_palette_t.
 */

#ifndef LH_DRAW_PALETTE_FIELDS_H
#define LH_DRAW_PALETTE_FIELDS_H

/**
 * @def LH_DRAW_PALETTE_SIZE
 * @brief The most colours one palette holds: what a 4-bit pixel can name.
 */
#define LH_DRAW_PALETTE_SIZE 16U

/**
 * @def lh_draw_palette_fields
 * @brief The colours of one palette:
 *
 * - `colors` — `0xRRGGBBAA` per index;
 * - `count` — how many of `colors` are in use, from index 0.
 *
 * @param color_type ::lh_u32_t.
 * @param size_type  ::lh_usize_t.
 */
#define lh_draw_palette_fields(color_type, size_type)                                              \
    color_type colors[LH_DRAW_PALETTE_SIZE];                                                       \
    size_type count

#endif /* LH_DRAW_PALETTE_FIELDS_H */
