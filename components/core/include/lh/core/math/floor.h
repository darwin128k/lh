/**
 * @file floor.h
 * @brief Floor division and modulo on ::lh_s64_t.
 *
 * ::lh_math_div / ::lh_math_mod (`lh/core/math/ops.h`) are plain wrappers around
 * `/` and `%`, which truncate toward zero - the wrong rounding for anything
 * indexed by whole units relative to an origin that can go negative (day
 * offsets before an epoch, seconds-of-day for a negative timestamp, etc).
 * ::lh_math_floor_div / ::lh_math_floor_mod round toward negative infinity
 * instead, so the remainder always has the sign of the divisor.
 *
 * Force-inline (like `lh/core/util/interval/wrap.h`): defined once here, no `.c`
 * file, so this stays a shared primitive instead of every caller hand-rolling
 * (or duplicating) the same truncate-then-adjust logic.
 */

#ifndef LH_MATH_FLOOR_H
#define LH_MATH_FLOOR_H

#include <lh/core/attribute/force_inline.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/math/ops.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Floor division: rounds toward negative infinity, unlike ::lh_math_div.
 *
 * @param a Dividend.
 * @param b Divisor (nonzero, any sign).
 * @return `floor(a / b)`.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_s64_t
lh_math_floor_div(lh_s64_t a, lh_s64_t b)
{
    const lh_s64_t q = lh_math_div(a, b);
    const lh_s64_t r = lh_math_mod(a, b);

    return (lh_math_ne(r, 0) && lh_math_ne(lh_math_is_negative(r), lh_math_is_negative(b)))
               ? lh_math_sub_one(q)
               : q;
}

/**
 * @brief ::lh_math_floor_div on 32-bit values.
 *
 * The same rounding without a 64-bit division: a CPU with no divider of
 * that width (the 68000) does one in a library call of thousands of cycles,
 * a 32-bit one in a fraction of it. For values a caller knows to fit.
 *
 * @param a Dividend.
 * @param b Divisor (nonzero, any sign; not `-1` with `a` at its minimum).
 * @return `floor(a / b)`.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_s32_t
lh_math_floor_div_s32(lh_s32_t a, lh_s32_t b)
{
    const lh_s32_t q = lh_math_div(a, b);
    /* The remainder from the quotient: a second division would cost as much
       as the first. */
    const lh_s32_t r = lh_math_sub(a, lh_math_mul(q, b));

    return (lh_math_ne(r, 0) && lh_math_ne(lh_math_is_negative(r), lh_math_is_negative(b)))
               ? lh_math_sub_one(q)
               : q;
}

/**
 * @brief Floor modulo: always has the sign of @p b, unlike ::lh_math_mod.
 *
 * @param a Dividend.
 * @param b Divisor (nonzero, any sign).
 * @return `a - b * lh_math_floor_div(a, b)`.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_s64_t
lh_math_floor_mod(lh_s64_t a, lh_s64_t b)
{
    return lh_math_sub(a, lh_math_mul(b, lh_math_floor_div(a, b)));
}

LH_COMPILER_EXTERN_C_END

#endif /* LH_MATH_FLOOR_H */
