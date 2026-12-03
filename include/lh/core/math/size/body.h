/**
 * @file body.h
 * @brief The one implementation of a 2D size, for any scalar.
 *
 * A size is its line's point type (`size_name##_t` is `point_name##_t`), so
 * most of this body calls the point's functions under width / height names.
 * The integer line instantiates it in lh/core/math/size.c, the fractional
 * line in lh/core/math/fsize.c; the declarations and their documentation
 * stay in each line's header.
 */

#ifndef LH_MATH_SIZE_BODY_H
#define LH_MATH_SIZE_BODY_H

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

/**
 * @def lh_math_size_body(size_name, point_name, scalar_type)
 * @brief Define every function of the size API for one line.
 *
 * Expands to function definitions; write it once at file scope of the
 * line's `.c`, after the line's header, with no trailing semicolon.
 */
#define lh_math_size_body(size_name, point_name, scalar_type)                                      \
    scalar_type size_name##_get_width(const size_name##_t *self)                                   \
    {                                                                                              \
        return point_name##_get_x(self);                                                           \
    }                                                                                              \
                                                                                                   \
    scalar_type size_name##_get_height(const size_name##_t *self)                                  \
    {                                                                                              \
        return point_name##_get_y(self);                                                           \
    }                                                                                              \
                                                                                                   \
    lh_void size_name##_set_width(size_name##_t *self, scalar_type width)                          \
    {                                                                                              \
        point_name##_set_x(self, width);                                                           \
    }                                                                                              \
                                                                                                   \
    lh_void size_name##_set_height(size_name##_t *self, scalar_type height)                        \
    {                                                                                              \
        point_name##_set_y(self, height);                                                          \
    }                                                                                              \
                                                                                                   \
    lh_void size_name##_init(size_name##_t *self, scalar_type width, scalar_type height)           \
    {                                                                                              \
        point_name##_init(self, width, height);                                                    \
    }                                                                                              \
                                                                                                   \
    lh_void size_name##_init_empty(size_name##_t *self)                                            \
    {                                                                                              \
        point_name##_init_empty(self);                                                             \
    }                                                                                              \
                                                                                                   \
    lh_bool_t size_name##_eq(const size_name##_t *a, const size_name##_t *b)                       \
    {                                                                                              \
        return point_name##_eq(a, b);                                                              \
    }                                                                                              \
                                                                                                   \
    lh_bool_t size_name##_equals(const size_name##_t *self, const size_name##_t *other)            \
    {                                                                                              \
        return point_name##_equals(self, other);                                                   \
    }                                                                                              \
                                                                                                   \
    lh_bool_t size_name##_is_at_least(const size_name##_t *self, const size_name##_t *minimum)     \
    {                                                                                              \
        return point_name##_is_at_least(self, minimum);                                            \
    }                                                                                              \
                                                                                                   \
    lh_bool_t size_name##_is_less(const size_name##_t *self, const size_name##_t *other)           \
    {                                                                                              \
        return point_name##_is_less(self, other);                                                  \
    }                                                                                              \
                                                                                                   \
    lh_bool_t size_name##_is_greater(const size_name##_t *self, const size_name##_t *other)        \
    {                                                                                              \
        return point_name##_is_greater(self, other);                                               \
    }                                                                                              \
                                                                                                   \
    lh_void size_name##_min(const size_name##_t *a, const size_name##_t *b, size_name##_t *out)    \
    {                                                                                              \
        point_name##_min(a, b, out);                                                               \
    }                                                                                              \
                                                                                                   \
    lh_void size_name##_max(const size_name##_t *a, const size_name##_t *b, size_name##_t *out)    \
    {                                                                                              \
        point_name##_max(a, b, out);                                                               \
    }                                                                                              \
                                                                                                   \
    lh_void size_name##_from_extent(const point_name##_t *min, const point_name##_t *max,          \
                                    size_name##_t *out)                                            \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        size_name##_t s;                                                                           \
        size_name##_init(lh_addr_of(s), point_name##_get_x(max) - point_name##_get_x(min),         \
                         point_name##_get_y(max) - point_name##_get_y(min));                       \
        lh_ptr_deref(out) = s;                                                                     \
    }                                                                                              \
                                                                                                   \
    lh_bool_t size_name##_is_empty(const size_name##_t *self)                                      \
    {                                                                                              \
        return lh_math_le(size_name##_get_width(self), 0) ||                                       \
               lh_math_le(size_name##_get_height(self), 0);                                        \
    }                                                                                              \
                                                                                                   \
    scalar_type size_name##_min_side(const size_name##_t *self)                                    \
    {                                                                                              \
        return lh_math_min(size_name##_get_width(self), size_name##_get_height(self));             \
    }                                                                                              \
                                                                                                   \
    lh_void size_name##_inset(const size_name##_t *self, scalar_type dx, scalar_type dy,           \
                              size_name##_t *out)                                                  \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        size_name##_t s;                                                                           \
        size_name##_init(lh_addr_of(s), size_name##_get_width(self) - dx - dx,                     \
                         size_name##_get_height(self) - dy - dy);                                  \
        lh_ptr_deref(out) = s;                                                                     \
    }

#endif /* LH_MATH_SIZE_BODY_H */
