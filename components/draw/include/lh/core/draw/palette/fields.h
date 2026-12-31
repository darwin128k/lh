/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_palette_t.
 */

#ifndef LH_DRAW_PALETTE_FIELDS_H
#define LH_DRAW_PALETTE_FIELDS_H

/**
 * @def lh_draw_palette_fields
 * @brief The colours one palette looks at:
 *
 * - `colors` — `0xRRGGBBAA` per index, owned by the caller;
 * - `count` — how many entries `colors` has, from index 0.
 *
 * @param color_type ::lh_u32_t.
 * @param size_type  ::lh_usize_t.
 */
#define lh_draw_palette_fields(color_type, size_type)                                              \
    const color_type *colors;                                                                      \
    size_type count

#endif /* LH_DRAW_PALETTE_FIELDS_H */
