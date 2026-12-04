/**
 * @file tiles.h
 * @brief A buffer of 4-bit tiles in the layout of the Mega Drive's VDP:
 *        ::lh_os_system_megadrive_tiles_t.
 *
 * The area is cut into tiles of 8 by 8 pixels, stored one after another row
 * by row (left to right, then down). A tile is 32 bytes: 8 rows of 4 bytes,
 * each byte two pixels, the left one in the high nibble. A pixel is an index
 * into a line of CRAM, not a colour: colours are turned into indices before
 * they get here (a converter with a palette, lh/core/draw/converter.h).
 *
 * The buffer may hold the whole screen or one piece of it
 * (lh/core/draw/pieces.h): its area says which pixels, in list coordinates,
 * on the tile grid. Filling cuts to the area, so the same list can be drawn
 * piece by piece. Its bytes go to VRAM as they are, one tile row of the
 * area after another (lh/os/system/megadrive/draw.h).
 *
 * The buffer owns nothing: the bytes are the caller's, at least
 * ::lh_os_system_megadrive_tiles_get_size_of_bytes of them.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_H

#include <lh/core/size.h>
#include <lh/core/math/rect.h>
#include <lh/os/system/megadrive/tiles/fields.h>

/**
 * @def LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE
 * @brief Pixels on each side of one tile.
 */
#define LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE 8

/**
 * @def LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE
 * @brief Bytes of one tile: 8 rows of 8 pixels, 4 bits each.
 */
#define LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE 32U

/**
 * @def LH_OS_SYSTEM_MEGADRIVE_TILES_ROW_PACKED_SIZE
 * @brief Bytes of one row of one tile.
 */
#define LH_OS_SYSTEM_MEGADRIVE_TILES_ROW_PACKED_SIZE 4U

/**
 * @struct lh_os_system_megadrive_tiles
 * @brief One buffer of 4-bit tiles over an area of the list.
 */
struct lh_os_system_megadrive_tiles
{
    /** Members: ::lh_os_system_megadrive_tiles_fields. */
    lh_os_system_megadrive_tiles_fields(lh_byte_t, lh_math_rect_t);
};

/** @copybrief lh_os_system_megadrive_tiles */
typedef struct lh_os_system_megadrive_tiles lh_os_system_megadrive_tiles_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The first byte of the first tile. */
const lh_byte_t *
lh_os_system_megadrive_tiles_get_data(const lh_os_system_megadrive_tiles_t *self);

/** @brief The first byte of the first tile, to write. */
lh_byte_t *
lh_os_system_megadrive_tiles_get_data_mut(lh_os_system_megadrive_tiles_t *self);

/** @brief Store the first byte of the first tile; it is not owned. */
lh_void
lh_os_system_megadrive_tiles_set_data(lh_os_system_megadrive_tiles_t *self, lh_byte_t *data);

/** @brief The pixels the buffer holds, in list coordinates. */
const lh_math_rect_t *
lh_os_system_megadrive_tiles_get_area(const lh_os_system_megadrive_tiles_t *self);

/** @brief The pixels the buffer holds, to change. */
lh_math_rect_t *
lh_os_system_megadrive_tiles_get_area_mut(lh_os_system_megadrive_tiles_t *self);

/**
 * @brief A byte of two pixels of the same index: @p index in both nibbles.
 *
 * @param index A palette index, below 16.
 * @return The byte `index * 0x11`.
 */
lh_byte_t
lh_os_system_megadrive_tiles_get_pair(lh_u8_t index);

/**
 * @brief Offset, from the start of a line (::lh_os_system_megadrive_tiles_get_line_mut),
 *        of the byte holding local pixel column @p x: its tile's 32 bytes
 *        times the tiles before it, plus half its column inside the tile.
 */
lh_usize_t
lh_os_system_megadrive_tiles_get_line_offset(lh_usize_t x);

/**
 * @brief Bytes from one pixel row's line to the next one's, when the next
 *        is local row @p next (counted from the area's top): 4 inside a
 *        tile, and from a tile's last row to the next row of tiles
 *        @p row_size less the 28 bytes already stepped.
 *
 * @param row_size Bytes of one row of tiles (::lh_os_system_megadrive_tiles_get_row_size_of_bytes).
 * @param next     The local row the step arrives at.
 */
lh_usize_t
lh_os_system_megadrive_tiles_get_line_step(lh_usize_t row_size, lh_usize_t next);

/**
 * @brief Point @p self at @p data, holding the pixels of @p area.
 *
 * @param self The buffer.
 * @param data At least as many bytes as the area's tiles take; not owned.
 * @param area On the tile grid; copied.
 */
lh_void
lh_os_system_megadrive_tiles_init(lh_os_system_megadrive_tiles_t *self, lh_byte_t *data,
                                  const lh_math_rect_t *area);

/**
 * @brief Whether pixel column @p x of the area is the high nibble of its byte
 *        (an even column counted from the area's left edge).
 */
lh_bool_t
lh_os_system_megadrive_tiles_is_high_nibble(const lh_os_system_megadrive_tiles_t *self,
                                            lh_math_scalar_t x);

/** @brief Tiles across the area. */
lh_usize_t
lh_os_system_megadrive_tiles_get_columns(const lh_os_system_megadrive_tiles_t *self);

/** @brief Tiles down the area. */
lh_usize_t
lh_os_system_megadrive_tiles_get_rows(const lh_os_system_megadrive_tiles_t *self);

/**
 * @brief Set local pixel columns [@p begin, @p end) of one pixel row to
 *        @p index: a whole tile row (4 bytes) at once, whole bytes where
 *        both pixels are covered, nibbles at the ends.
 *
 * The row's bytes are found by addition only: a tile is 32 bytes on from the
 * one before it. The fast form: nothing is checked.
 *
 * @param line  The row's first byte (::lh_os_system_megadrive_tiles_get_line_mut),
 *              word-aligned.
 * @param begin The first column, counted from the area's left edge.
 * @param end   One past the last column; not below @p begin.
 * @param index A palette index, below 16.
 */
lh_void
lh_os_system_megadrive_tiles_fill_line(lh_byte_t *line, lh_usize_t begin, lh_usize_t end,
                                       lh_u8_t index);

/** @brief Bytes of one row of tiles across the area. */
lh_usize_t
lh_os_system_megadrive_tiles_get_row_size_of_bytes(const lh_os_system_megadrive_tiles_t *self);

/** @brief Bytes the area's tiles take: what ::lh_os_system_megadrive_tiles_init needs. */
lh_usize_t
lh_os_system_megadrive_tiles_get_size_of_bytes(const lh_os_system_megadrive_tiles_t *self);

/**
 * @brief Offset of the first byte of the tile holding pixel (@p x, @p y).
 *
 * The fast form: the pixel must be inside the area; nothing is checked.
 */
lh_usize_t
lh_os_system_megadrive_tiles_get_tile_offset(const lh_os_system_megadrive_tiles_t *self,
                                             lh_math_scalar_t x, lh_math_scalar_t y);

/**
 * @brief The first byte of row @p row of tiles (counted from the area's top).
 *
 * @param self The buffer.
 * @param row  Below ::lh_os_system_megadrive_tiles_get_rows (not checked).
 */
const lh_byte_t *
lh_os_system_megadrive_tiles_get_row(const lh_os_system_megadrive_tiles_t *self, lh_usize_t row);

/**
 * @brief The first byte of pixel row @p y in the first tile column: where
 *        ::lh_os_system_megadrive_tiles_fill_line writes that row.
 *
 * The fast form: @p y must be inside the area; nothing is checked.
 */
lh_byte_t *
lh_os_system_megadrive_tiles_get_line_mut(lh_os_system_megadrive_tiles_t *self, lh_math_scalar_t y);

/**
 * @brief Offset of the byte holding pixel (@p x, @p y) (with its neighbour).
 *
 * The fast form: the pixel must be inside the area; nothing is checked.
 */
lh_usize_t
lh_os_system_megadrive_tiles_get_offset(const lh_os_system_megadrive_tiles_t *self,
                                        lh_math_scalar_t x, lh_math_scalar_t y);

/**
 * @brief The first byte of the tile holding pixel (@p x, @p y), inside the
 *        area (not checked).
 */
const lh_byte_t *
lh_os_system_megadrive_tiles_get_tile(const lh_os_system_megadrive_tiles_t *self,
                                      lh_math_scalar_t x, lh_math_scalar_t y);

/** @brief Set every pixel of the area to @p index. */
lh_void
lh_os_system_megadrive_tiles_clear(lh_os_system_megadrive_tiles_t *self, lh_u8_t index);

/**
 * @brief Set @p width pixels from (@p x, @p y) to the right to @p index:
 *        whole bytes where both pixels are covered, nibbles at the ends.
 *
 * The fast form: the span must be inside the area; nothing is checked.
 */
lh_void
lh_os_system_megadrive_tiles_fill_span(lh_os_system_megadrive_tiles_t *self, lh_math_scalar_t x,
                                       lh_math_scalar_t y, lh_math_scalar_t width, lh_u8_t index);

/**
 * @brief Set the pixels of @p rect inside the area to @p index; the rest of
 *        @p rect is left out.
 */
lh_void
lh_os_system_megadrive_tiles_fill_rect(lh_os_system_megadrive_tiles_t *self,
                                       const lh_math_rect_t *rect, lh_u8_t index);

/** @brief The index of pixel (@p x, @p y), inside the area (not checked). */
lh_u8_t
lh_os_system_megadrive_tiles_get_index(const lh_os_system_megadrive_tiles_t *self,
                                       lh_math_scalar_t x, lh_math_scalar_t y);

/**
 * @brief Set pixel (@p x, @p y), inside the area (not checked), to @p index,
 *        keeping the other pixel of its byte.
 */
lh_void
lh_os_system_megadrive_tiles_set_index(lh_os_system_megadrive_tiles_t *self, lh_math_scalar_t x,
                                       lh_math_scalar_t y, lh_u8_t index);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_H */
