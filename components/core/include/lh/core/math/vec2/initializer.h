/**
 * @file initializer.h
 * @brief Brace-enclosed initializer macro for ::lh_math_vec2_t.
 */

#ifndef LH_MATH_VEC2_INITIALIZER_H
#define LH_MATH_VEC2_INITIALIZER_H

#include <lh/core/math/fpoint/initializer.h>

/**
 * @def lh_math_vec2_initializer(x, y)
 * @brief Produces a brace-enclosed initializer for ::lh_math_vec2_t.
 *
 * A vec2 is the fractional point type, so this is
 * ::lh_math_fpoint_initializer: @p x goes to `x`, @p y to `y`.
 *
 * @param x Value for @c x.
 * @param y Value for @c y.
 *
 * Example usage:
 * @code{.c}
 * static const lh_math_vec2_t v = lh_math_vec2_initializer(1.0f, 2.0f);
 * @endcode
 *
 * @see lh_initializer
 * @see lh_math_vec2_t
 */
#define lh_math_vec2_initializer(x, y) lh_math_fpoint_initializer(x, y)

#endif /* LH_MATH_VEC2_INITIALIZER_H */
