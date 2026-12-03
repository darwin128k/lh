/**
 * @file tiles.h
 * @brief A buffer of 4-bit tiles, and the rasterizer into it: ::lh_draw_tiles_t.
 *
 * The pixel layout of tile hardware such as the Mega Drive's VDP: the area
 * is cut into tiles of 8 by 8 pixels, stored one after another row by row
 * (left to right, then down). A tile is 32 bytes: 8 rows of 4 bytes, each
 * byte two pixels, the left one in the high nibble. A pixel is an index into
 * a palette (lh/core/draw/palette.h), not a colour.
 *
 * The buffer may hold the whole screen or one band of it (lh/core/draw/tiles/bands.h):
 * its area says which pixels, in list coordinates, on the tile grid. Filling
 * cuts to the area, so the same list can be drawn band by band.
 *
 * Colours come in as `0xRRGGBBAA` and are turned into the nearest palette
 * index. There is no blending on such hardware: an alpha below
 * ::LH_DRAW_TILES_ALPHA_THRESHOLD draws nothing, any other draws the colour
 * as if opaque.
 *
 * The buffer owns nothing: the bytes and the palette are the caller's.
 * Plugged under the machine through lh/core/draw/tiles/backend.h.
 */

#ifndef LH_DRAW_TILES_H
#define LH_DRAW_TILES_H

#include <lh/core/draw/palette.h>
#include <lh/core/draw/tiles/fields.h>
#include <lh/core/math/rect.h>

/**
 * @def LH_DRAW_TILES_TILE_SIZE
 * @brief Pixels on each side of one tile.
 */
#define LH_DRAW_TILES_TILE_SIZE 8

/**
 * @def LH_DRAW_TILES_TILE_PACKED_SIZE
 * @brief Bytes of one tile: 8 rows of 8 pixels, 4 bits each.
 */
#define LH_DRAW_TILES_TILE_PACKED_SIZE 32U

/**
 * @def LH_DRAW_TILES_ROW_PACKED_SIZE
 * @brief Bytes of one row of one tile.
 */
#define LH_DRAW_TILES_ROW_PACKED_SIZE 4U

/**
 * @def LH_DRAW_TILES_ALPHA_THRESHOLD
 * @brief The least alpha that draws: below it a colour is left out.
 */
#define LH_DRAW_TILES_ALPHA_THRESHOLD 0x80U

/**
 * @struct lh_draw_tiles
 * @brief One buffer of 4-bit tiles over an area of the list.
 */
struct lh_draw_tiles
{
    /** Members: ::lh_draw_tiles_fields. */
    lh_draw_tiles_fields(lh_byte_t, lh_math_rect_t, lh_draw_palette_t);
};

/** @copybrief lh_draw_tiles */
typedef struct lh_draw_tiles lh_draw_tiles_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The first byte of the first tile. */
const lh_byte_t *
lh_draw_tiles_get_data(const lh_draw_tiles_t *self);

/** @brief The first byte of the first tile, to write. */
lh_byte_t *
lh_draw_tiles_get_data_mut(lh_draw_tiles_t *self);

/** @brief Store the first byte of the first tile; it is not owned. */
lh_void
lh_draw_tiles_set_data(lh_draw_tiles_t *self, lh_byte_t *data);

/** @brief The pixels the buffer holds, in list coordinates. */
const lh_math_rect_t *
lh_draw_tiles_get_area(const lh_draw_tiles_t *self);

/** @brief The area, to change in place (keep it on the tile grid). */
lh_math_rect_t *
lh_draw_tiles_get_area_mut(lh_draw_tiles_t *self);

/** @brief The palette the indices name. */
const lh_draw_palette_t *
lh_draw_tiles_get_palette(const lh_draw_tiles_t *self);

/** @brief Store the palette; it is not owned. */
lh_void
lh_draw_tiles_set_palette(lh_draw_tiles_t *self, const lh_draw_palette_t *palette);

/**
 * @brief @p rect grown out to the tile grid: the smallest rectangle of whole
 *        tiles that holds it.
 *
 * The fast form: @p rect must not be negative (cut it to the screen first).
 * An empty @p rect gives an empty result.
 */
lh_void
lh_draw_tiles_round_out(const lh_math_rect_t *rect, lh_math_rect_t *out);

/** @brief A byte with both of its pixels at palette index @p index (`0..15`). */
lh_byte_t
lh_draw_tiles_get_pair(lh_u8_t index);

/**
 * @brief Describe a buffer at @p data holding @p area, naming colours of
 *        @p palette.
 *
 * @param self    Buffer to set up.
 * @param data    At least ::lh_draw_tiles_get_size_of_bytes bytes; not owned.
 * @param area    Pixels held, on the tile grid (::lh_draw_tiles_round_out).
 * @param palette Colours the indices name; not owned, not empty.
 */
lh_void
lh_draw_tiles_init(lh_draw_tiles_t *self, lh_byte_t *data, const lh_math_rect_t *area,
                   const lh_draw_palette_t *palette);

/**
 * @brief True when pixel column @p x (list coordinates) is the left pixel of
 *        its byte, the high nibble.
 */
lh_bool_t
lh_draw_tiles_is_high_nibble(const lh_draw_tiles_t *self, lh_math_scalar_t x);

/** @brief Tiles in one row of the area. */
lh_usize_t
lh_draw_tiles_get_columns(const lh_draw_tiles_t *self);

/** @brief Bytes the area takes: its tiles times ::LH_DRAW_TILES_TILE_PACKED_SIZE. */
lh_usize_t
lh_draw_tiles_get_size_of_bytes(const lh_draw_tiles_t *self);

/**
 * @brief Bytes from the first tile to the first byte of the tile holding
 *        pixel (@p x, @p y) (list coordinates).
 *
 * The fast form: the pixel is not checked and must lie inside the area.
 */
lh_usize_t
lh_draw_tiles_get_tile_offset(const lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y);

/**
 * @brief Bytes from the first tile to the byte holding pixel (@p x, @p y)
 *        (list coordinates).
 *
 * The fast form: the pixel is not checked and must lie inside the area.
 */
lh_usize_t
lh_draw_tiles_get_offset(const lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y);

/**
 * @brief The 32 bytes of the tile that holds pixel (@p x, @p y); the pixel is
 *        not checked.
 */
const lh_byte_t *
lh_draw_tiles_get_tile(const lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y);

/** @brief Every pixel of the area to @p index (`0..15`, not checked). */
lh_void
lh_draw_tiles_clear(lh_draw_tiles_t *self, lh_u8_t index);

/** @brief The palette index of pixel (@p x, @p y); the pixel is not checked. */
lh_u8_t
lh_draw_tiles_get_index(const lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y);

/**
 * @brief Store palette index @p index (`0..15`) at pixel (@p x, @p y); neither
 *        is checked.
 */
lh_void
lh_draw_tiles_set_index(lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y,
                        lh_u8_t index);

/**
 * @brief @p index over @p width pixels from (@p x, @p y) to the right; whole
 *        bytes where two pixels share one.
 *
 * The fast form: the span is not checked and must lie inside the area.
 */
lh_void
lh_draw_tiles_fill_span(lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y,
                        lh_math_scalar_t width, lh_u8_t index);

/**
 * @brief Fill @p rect (list coordinates) with palette index @p index, cut to
 *        the area. Any rectangle is accepted.
 */
lh_void
lh_draw_tiles_fill_rect(lh_draw_tiles_t *self, const lh_math_rect_t *rect, lh_u8_t index);

/**
 * @brief Fill @p rect with the palette colour nearest to @p color
 *        (::lh_draw_palette_find_nearest), or with nothing when its alpha is
 *        below ::LH_DRAW_TILES_ALPHA_THRESHOLD.
 */
lh_void
lh_draw_tiles_fill_rect_color(lh_draw_tiles_t *self, const lh_math_rect_t *rect, lh_u32_t color);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_TILES_H */
