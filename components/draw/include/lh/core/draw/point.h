/**
 * @file point.h
 * @brief One point (or one size) as the drawing format stores it.
 *
 * An ::lh_math_point_t is stored as two coordinates
 * (lh/core/draw/scalar.h): `x`, then `y`. An ::lh_math_size_t is the same
 * type, so a size is stored the same way: `width`, then `height`. The rect
 * (lh/core/draw/rect.h) is an origin and a size, so it is two of these.
 */

#ifndef LH_DRAW_POINT_H
#define LH_DRAW_POINT_H

#include <lh/core/draw/scalar.h>
#include <lh/core/math/point.h>

/**
 * @def LH_DRAW_POINT_PACKED_SIZE
 * @brief Bytes of one stored point: two coordinates.
 */
#define LH_DRAW_POINT_PACKED_SIZE (2U * LH_DRAW_SCALAR_PACKED_SIZE)

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief True when both coordinates of @p self fit the format
 *        (::lh_draw_scalar_is_packable).
 */
lh_bool_t
lh_draw_point_is_packable(const lh_math_point_t *self);

/**
 * @brief Write @p self into @p out: `x`, then `y`.
 *
 * The fast form: the range is not checked (::lh_draw_point_is_packable).
 *
 * @param self Point to store.
 * @param out  Destination for exactly ::LH_DRAW_POINT_PACKED_SIZE bytes.
 */
lh_void
lh_draw_point_pack(const lh_math_point_t *self, lh_byte_ptr out);

/**
 * @brief Read a point written by ::lh_draw_point_pack into @p self.
 *
 * Every four bytes are a valid point.
 *
 * @param self Point to fill.
 * @param in   Source of exactly ::LH_DRAW_POINT_PACKED_SIZE bytes.
 */
lh_void
lh_draw_point_unpack(lh_math_point_t *self, const lh_byte_ptr in);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_POINT_H */
