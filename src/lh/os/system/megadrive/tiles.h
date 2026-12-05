/**
 * @file tiles.h
 * @brief A buffer of 4-bit tiles in the layout of the Mega Drive's VDP, in
 *        the order of the screen's tiles: ::lh_os_system_megadrive_tiles_t.
 *
 * The area is cut into tiles of 8 by 8 pixels. A tile is 32 bytes: 8 rows of
 * 4 bytes, each byte two pixels, the left one in the high nibble — the VDP's
 * own layout. The tiles follow each other in an order
 * (lh/os/system/megadrive/tiles/order.h): by columns (down each column, then
 * the next) or by rows (across each row, then the next). A line — a column
 * of tiles or a row of tiles — is one run of memory; with the screen's tiles
 * in VRAM in the same order (lh/os/system/megadrive/screen.h) it goes up in
 * one DMA.
 *
 * Filling a rectangle writes, in each column of tiles it crosses, the rows of
 * those tiles as longs (a mask at its left and right edge): by columns they
 * follow each other all the way down, by rows within one tile.
 *
 * A pixel is an index into a line of CRAM, not a colour: colours are turned
 * into indices before they get here (a converter with a palette,
 * lh/core/draw/converter.h).
 *
 * The buffer may hold the whole screen or one piece of it
 * (lh/core/draw/pieces.h): its area says which pixels, in list coordinates,
 * on the tile grid. Filling cuts to the area, so the same list can be drawn
 * piece by piece.
 *
 * The buffer owns nothing: the bytes are the caller's, word-aligned, at least
 * ::lh_os_system_megadrive_tiles_get_size_of_bytes of them.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_H

#include <lh/core/math/rect.h>
#include <lh/os/system/megadrive/tiles/fields.h>
#include <lh/os/system/megadrive/tiles/order.h>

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
 * @brief Bytes of one row of one tile: one long.
 */
#define LH_OS_SYSTEM_MEGADRIVE_TILES_ROW_PACKED_SIZE 4U

/**
 * @struct lh_os_system_megadrive_tiles
 * @brief One buffer of 4-bit tiles over an area of the list.
 */
struct lh_os_system_megadrive_tiles
{
    /** Members: ::lh_os_system_megadrive_tiles_fields. */
    lh_os_system_megadrive_tiles_fields(lh_byte_t, lh_math_rect_t,
                                        lh_os_system_megadrive_tiles_order_t);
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

/** @brief The order the tiles follow each other in memory. */
lh_os_system_megadrive_tiles_order_t
lh_os_system_megadrive_tiles_get_order(const lh_os_system_megadrive_tiles_t *self);

/** @brief Store the order the tiles follow each other in memory. */
lh_void
lh_os_system_megadrive_tiles_set_order(lh_os_system_megadrive_tiles_t *self,
                                       lh_os_system_megadrive_tiles_order_t order);

/**
 * @brief A byte of two pixels of the same index: @p index in both nibbles.
 *
 * @param index A palette index, below 16.
 * @return The byte `index * 0x11`.
 */
lh_byte_t
lh_os_system_megadrive_tiles_get_pair(lh_u8_t index);

/**
 * @brief The mask of pixels [@p begin, @p end) of a tile row, as a long read
 *        from memory: the nibbles of those pixels set, the rest clear.
 *
 * Made by shifts in the VDP's order (pixel 0 in the top nibble) and laid out
 * as big-endian bytes (lh_bit_pack_be32), so it matches a tile row read as a
 * long on the big-endian 68000 and on a little-endian test host alike; on
 * the 68000 the packing is no code at all.
 *
 * @param begin The first pixel, below 8.
 * @param end   One past the last, at most 8, above @p begin.
 */
lh_u32_t
lh_os_system_megadrive_tiles_get_mask(lh_usize_t begin, lh_usize_t end);

/**
 * @brief Write @p word into @p count consecutive tile rows from @p at, only
 *        where @p mask is set (all of it when @p mask is all ones).
 *
 * The fast form: nothing is checked.
 *
 * @param at    The first row, word-aligned.
 * @param count Rows to write.
 * @param word  The row of the index (::lh_os_system_megadrive_tiles_get_word).
 * @param mask  The pixels to change (::lh_os_system_megadrive_tiles_get_mask).
 */
lh_void
lh_os_system_megadrive_tiles_fill_column(lh_u32_t *at, lh_usize_t count, lh_u32_t word,
                                         lh_u32_t mask);

/**
 * @brief A row of a tile, 8 pixels of @p index: the pair in all four bytes.
 *
 * Made by shifts: the 68000 has no 32-bit multiply.
 */
lh_u32_t
lh_os_system_megadrive_tiles_get_word(lh_u8_t index);

/**
 * @brief Point @p self at @p data, holding the pixels of @p area, its tiles
 *        in @p order.
 *
 * @param self  The buffer.
 * @param data  Word-aligned, at least as many bytes as the area's tiles take;
 *              not owned.
 * @param area  On the tile grid; copied.
 * @param order The order of the tiles in @p data.
 */
lh_void
lh_os_system_megadrive_tiles_init(lh_os_system_megadrive_tiles_t *self, lh_byte_t *data,
                                  const lh_math_rect_t *area,
                                  lh_os_system_megadrive_tiles_order_t order);

/** @brief Whether the tiles follow each other by columns. */
lh_bool_t
lh_os_system_megadrive_tiles_is_by_columns(const lh_os_system_megadrive_tiles_t *self);

/** @brief Tiles across the area. */
lh_usize_t
lh_os_system_megadrive_tiles_get_columns(const lh_os_system_megadrive_tiles_t *self);

/** @brief Tiles down the area. */
lh_usize_t
lh_os_system_megadrive_tiles_get_rows(const lh_os_system_megadrive_tiles_t *self);

/**
 * @brief Lines of tiles: columns when the order is by columns, rows when it
 *        is by rows.
 */
lh_usize_t
lh_os_system_megadrive_tiles_get_lines(const lh_os_system_megadrive_tiles_t *self);

/**
 * @brief Tiles in one line: the rows of the area by columns, its columns by
 *        rows.
 */
lh_usize_t
lh_os_system_megadrive_tiles_get_line_tiles(const lh_os_system_megadrive_tiles_t *self);

/**
 * @brief How many of @p count pixel rows from row @p y of the area (counted
 *        from its top) follow each other in memory, as longs: all of them by
 *        columns, up to the bottom of the tile by rows.
 *
 * @param self  The buffer.
 * @param y     A row of the area, from its top.
 * @param count Rows wanted, at least 1.
 */
lh_usize_t
lh_os_system_megadrive_tiles_get_run_rows(const lh_os_system_megadrive_tiles_t *self, lh_usize_t y,
                                          lh_usize_t count);

/** @brief The column of tiles, from the area's left edge, line @p line starts in. */
lh_usize_t
lh_os_system_megadrive_tiles_get_line_column(const lh_os_system_megadrive_tiles_t *self,
                                             lh_usize_t line);

/** @brief The row of tiles, from the area's top, line @p line starts in. */
lh_usize_t
lh_os_system_megadrive_tiles_get_line_row(const lh_os_system_megadrive_tiles_t *self,
                                          lh_usize_t line);

/** @brief Bytes of one line of tiles: 32 per tile of it. */
lh_usize_t
lh_os_system_megadrive_tiles_get_line_size_of_bytes(const lh_os_system_megadrive_tiles_t *self);

/** @brief Bytes the area's tiles take: what ::lh_os_system_megadrive_tiles_init needs. */
lh_usize_t
lh_os_system_megadrive_tiles_get_size_of_bytes(const lh_os_system_megadrive_tiles_t *self);

/** @brief Bytes from a tile to the one on its right. */
lh_usize_t
lh_os_system_megadrive_tiles_get_step_across(const lh_os_system_megadrive_tiles_t *self);

/** @brief Bytes from a tile to the one below it. */
lh_usize_t
lh_os_system_megadrive_tiles_get_step_down(const lh_os_system_megadrive_tiles_t *self);

/**
 * @brief The first byte of line @p line of tiles (counted from the area's
 *        left edge by columns, from its top by rows): its tiles follow.
 *
 * @param self The buffer.
 * @param line Below ::lh_os_system_megadrive_tiles_get_lines (not checked).
 */
const lh_byte_t *
lh_os_system_megadrive_tiles_get_line(const lh_os_system_megadrive_tiles_t *self, lh_usize_t line);

/**
 * @brief Offset of the byte holding pixel (@p x, @p y) (with its neighbour).
 *
 * The fast form: the pixel must be inside the area; nothing is checked.
 */
lh_usize_t
lh_os_system_megadrive_tiles_get_offset(const lh_os_system_megadrive_tiles_t *self,
                                        lh_math_scalar_t x, lh_math_scalar_t y);

/** @brief Set every pixel of the area to @p index. */
lh_void
lh_os_system_megadrive_tiles_clear(lh_os_system_megadrive_tiles_t *self, lh_u8_t index);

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

/**
 * @brief Set the pixels of @p rect inside the area to @p index, assuming @p rect
 *        already lies inside ::lh_os_system_megadrive_tiles_get_area.
 *
 * The fast form of ::lh_os_system_megadrive_tiles_fill_rect: nothing is
 * clipped against the area; empty rectangles do nothing.
 */
lh_void
lh_os_system_megadrive_tiles_fill_rect_inside(lh_os_system_megadrive_tiles_t *self,
                                              const lh_math_rect_t *rect, lh_u8_t index);

/**
 * @brief Set the pixels of @p rect inside the area to @p index; the rest of
 *        @p rect is left out.
 *
 * Column of tiles by column: the rows that follow each other in memory
 * (::lh_os_system_megadrive_tiles_get_run_rows) at a time, whole where the
 * column is covered, masked at the left and right edge.
 */
lh_void
lh_os_system_megadrive_tiles_fill_rect(lh_os_system_megadrive_tiles_t *self,
                                       const lh_math_rect_t *rect, lh_u8_t index);

/**
 * @brief Set @p width pixels from (@p x, @p y) to the right to @p index; the
 *        part outside the area is left out.
 */
lh_void
lh_os_system_megadrive_tiles_fill_span(lh_os_system_megadrive_tiles_t *self, lh_math_scalar_t x,
                                       lh_math_scalar_t y, lh_math_scalar_t width, lh_u8_t index);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_H */
