/**
 * @file rect.h
 * @brief One rectangle as the drawing format stores it.
 *
 * An ::lh_math_rect_t is stored as its origin, then its size, each a point
 * of the format (lh/core/draw/point.h): `x`, `y`, `width`, `height`, four
 * signed 16-bit little-endian coordinates. A filled rectangle, a clip and
 * the ink of a chunk (lh/core/draw/chunk/header.h) are all stored this way.
 *
 * ::lh_draw_rect_round_out grows a rectangle out to whole cells of a grid:
 * what a player that draws piece by piece (lh/core/draw/pieces.h) redraws.
 */

#ifndef LH_DRAW_RECT_H
#define LH_DRAW_RECT_H

#include <lh/core/draw/point.h>
#include <lh/core/math/rect.h>

/**
 * @def LH_DRAW_RECT_PACKED_SIZE
 * @brief Bytes of one stored rectangle: origin and size.
 */
#define LH_DRAW_RECT_PACKED_SIZE (2U * LH_DRAW_POINT_PACKED_SIZE)

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief True when the origin and the size of @p self fit the format
 *        (::lh_draw_point_is_packable).
 */
lh_bool_t
lh_draw_rect_is_packable(const lh_math_rect_t *self);

/**
 * @brief Write @p self into @p out: origin, then size.
 *
 * The fast form: the range is not checked (::lh_draw_rect_is_packable).
 *
 * @param self Rectangle to store.
 * @param out  Destination for exactly ::LH_DRAW_RECT_PACKED_SIZE bytes.
 */
lh_void
lh_draw_rect_pack(const lh_math_rect_t *self, lh_byte_ptr out);

/**
 * @brief Read a rectangle written by ::lh_draw_rect_pack into @p self.
 *
 * Every eight bytes are a rectangle; a negative size is read as it is and
 * is empty for ::lh_math_rect_is_empty.
 *
 * @param self Rectangle to fill.
 * @param in   Source of exactly ::LH_DRAW_RECT_PACKED_SIZE bytes.
 */
lh_void
lh_draw_rect_unpack(lh_math_rect_t *self, const lh_byte_ptr in);

/**
 * @brief ::lh_draw_rect_round_out in 32-bit arithmetic: the fast form.
 *
 * Exact when @p self and @p cell hold coordinates of the format
 * (::lh_draw_rect_is_packable, ::lh_draw_point_is_packable): every sum and
 * product then fits in 32 bits. Nothing is checked, and @p self must not be
 * empty.
 *
 * @param self Rectangle to cover; not empty.
 * @param cell Size of one grid cell; width and height above `0`.
 * @param out  Receives the result.
 */
lh_void
lh_draw_rect_round_out_s32(const lh_math_rect_t *self, const lh_math_size_t *cell,
                           lh_math_rect_t *out);

/**
 * @brief The smallest rectangle on the grid of @p cell that covers @p self.
 *
 * The grid starts at `(0, 0)` and repeats every `cell` in both directions,
 * negative coordinates too: each edge moves outward to the nearest grid line.
 *
 * Coordinates of the format go through ::lh_draw_rect_round_out_s32; any
 * other through 64-bit arithmetic, which a CPU without a 64-bit divider (the
 * 68000) pays tens of thousands of cycles for.
 *
 * @param self Rectangle to cover.
 * @param cell Size of one grid cell; width and height above `0`.
 * @param out  Receives the result; empty when @p self is empty.
 */
lh_void
lh_draw_rect_round_out(const lh_math_rect_t *self, const lh_math_size_t *cell, lh_math_rect_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_RECT_H */
