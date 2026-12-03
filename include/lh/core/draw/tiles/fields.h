/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_tiles_t.
 */

#ifndef LH_DRAW_TILES_FIELDS_H
#define LH_DRAW_TILES_FIELDS_H

/**
 * @def lh_draw_tiles_fields
 * @brief One buffer of 4-bit tiles:
 *
 * - `data` — the first byte of the first tile, not owned;
 * - `area` — the pixels the buffer holds, in list coordinates, on the tile
 *   grid (origin and size multiples of ::LH_DRAW_TILES_TILE_SIZE);
 * - `palette` — the colours its indices name, not owned.
 *
 * @param byte_type    ::lh_byte_t.
 * @param rect_type    ::lh_math_rect_t.
 * @param palette_type ::lh_draw_palette_t.
 */
#define lh_draw_tiles_fields(byte_type, rect_type, palette_type)                                   \
    byte_type *data;                                                                               \
    rect_type area;                                                                                \
    const palette_type *palette

#endif /* LH_DRAW_TILES_FIELDS_H */
