/**
 * @file scalar.h
 * @brief One coordinate as the drawing format stores it.
 *
 * The drawing format (lh/core/draw) keeps every coordinate as a signed
 * 16-bit integer, two little-endian bytes. The byte order is fixed, so a
 * list recorded on one machine plays the same on any other (the 68000 of the
 * Mega Drive reads the bytes a PC wrote). There are no floats in the format:
 * a 68881 keeps more precision than a PC, and bit-exact output would differ.
 *
 * In memory a coordinate is an ::lh_math_scalar_t. Only a value inside
 * ::LH_S16_T_MIN .. ::LH_S16_T_MAX can be stored; ::lh_draw_scalar_is_packable
 * says so. The point (lh/core/draw/point.h) and the rect
 * (lh/core/draw/rect.h) are built from this brick.
 */

#ifndef LH_DRAW_SCALAR_H
#define LH_DRAW_SCALAR_H

#include <lh/core/bool.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/math/scalar.h>

/**
 * @def LH_DRAW_SCALAR_PACKED_SIZE
 * @brief Bytes of one stored coordinate.
 */
#define LH_DRAW_SCALAR_PACKED_SIZE 2U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief True when @p value fits the format: ::LH_S16_T_MIN .. ::LH_S16_T_MAX.
 */
lh_bool_t
lh_draw_scalar_is_packable(lh_math_scalar_t value);

/**
 * @brief Write @p value into @p out as two little-endian bytes.
 *
 * The fast form: @p value is not checked. Outside the s16 range only its
 * low 16 bits are written; check first with ::lh_draw_scalar_is_packable.
 *
 * @param value Coordinate to store.
 * @param out   Destination for exactly ::LH_DRAW_SCALAR_PACKED_SIZE bytes.
 */
lh_void
lh_draw_scalar_pack(lh_math_scalar_t value, lh_byte_ptr out);

/**
 * @brief Read a coordinate written by ::lh_draw_scalar_pack.
 *
 * Every two bytes are a valid coordinate: the result is sign-extended from
 * 16 bits, so it lies in ::LH_S16_T_MIN .. ::LH_S16_T_MAX.
 *
 * @param in Source of exactly ::LH_DRAW_SCALAR_PACKED_SIZE bytes.
 * @return The coordinate.
 */
lh_math_scalar_t
lh_draw_scalar_unpack(const lh_byte_ptr in);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_SCALAR_H */
