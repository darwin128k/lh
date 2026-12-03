/**
 * @file body.h
 * @brief The one implementation of a 2D point, for any scalar.
 *
 * Both geometry lines are the same code: the integer line instantiates it on
 * ::lh_math_scalar_t (lh/core/math/point.c), the fractional line on
 * ::lh_math_fscalar_t (lh/core/math/fpoint.c). `point_name` is the prefix
 * of the line's functions and type (`point_name##_t` must be a struct of
 * ::lh_math_point_fields); every declaration, with its documentation, stays
 * in the line's own header. Only the level-1 accessors name a field.
 */

#ifndef LH_MATH_POINT_BODY_H
#define LH_MATH_POINT_BODY_H

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

/**
 * @def lh_math_point_body(point_name, scalar_type)
 * @brief Define every function of the point API for one line.
 *
 * Expands to function definitions; write it once at file scope of the
 * line's `.c`, after the line's header, with no trailing semicolon.
 */
#define lh_math_point_body(point_name, scalar_type)                                                \
    scalar_type point_name##_get_x(const point_name##_t *self)                                     \
    {                                                                                              \
        lh_assert_runtime_ref(self);                                                               \
        return self->x;                                                                            \
    }                                                                                              \
                                                                                                   \
    scalar_type point_name##_get_y(const point_name##_t *self)                                     \
    {                                                                                              \
        lh_assert_runtime_ref(self);                                                               \
        return self->y;                                                                            \
    }                                                                                              \
                                                                                                   \
    lh_void point_name##_set_x(point_name##_t *self, scalar_type x)                                \
    {                                                                                              \
        lh_assert_runtime_ref(self);                                                               \
        self->x = x;                                                                               \
    }                                                                                              \
                                                                                                   \
    lh_void point_name##_set_y(point_name##_t *self, scalar_type y)                                \
    {                                                                                              \
        lh_assert_runtime_ref(self);                                                               \
        self->y = y;                                                                               \
    }                                                                                              \
                                                                                                   \
    lh_void point_name##_init(point_name##_t *self, scalar_type x, scalar_type y)                  \
    {                                                                                              \
        point_name##_set_x(self, x);                                                               \
        point_name##_set_y(self, y);                                                               \
    }                                                                                              \
                                                                                                   \
    lh_bool_t point_name##_eq(const point_name##_t *a, const point_name##_t *b)                    \
    {                                                                                              \
        lh_return_if(a == b, lh_bool_true);                                                        \
        return lh_math_eq(point_name##_get_x(a), point_name##_get_x(b)) &&                         \
               lh_math_eq(point_name##_get_y(a), point_name##_get_y(b));                           \
    }                                                                                              \
                                                                                                   \
    lh_bool_t point_name##_is_at_least(const point_name##_t *self, const point_name##_t *minimum)  \
    {                                                                                              \
        const scalar_type self_x = point_name##_get_x(self);                                       \
        const scalar_type minimum_x = point_name##_get_x(minimum);                                 \
                                                                                                   \
        if (lh_math_ne(self_x, minimum_x))                                                         \
        {                                                                                          \
            return lh_cast_static(lh_bool_t, lh_math_gt(self_x, minimum_x));                       \
        }                                                                                          \
        const scalar_type self_y = point_name##_get_y(self);                                       \
        const scalar_type minimum_y = point_name##_get_y(minimum);                                 \
                                                                                                   \
        return lh_cast_static(lh_bool_t, lh_math_ge(self_y, minimum_y));                           \
    }                                                                                              \
                                                                                                   \
    lh_bool_t point_name##_in_extent(const point_name##_t *self, const point_name##_t *min,        \
                                     const point_name##_t *max)                                    \
    {                                                                                              \
        if (lh_math_lt(point_name##_get_x(self), point_name##_get_x(min)))                         \
        {                                                                                          \
            return lh_bool_false;                                                                  \
        }                                                                                          \
        if (lh_math_lt(point_name##_get_y(self), point_name##_get_y(min)))                         \
        {                                                                                          \
            return lh_bool_false;                                                                  \
        }                                                                                          \
        if (lh_math_ge(point_name##_get_x(self), point_name##_get_x(max)))                         \
        {                                                                                          \
            return lh_bool_false;                                                                  \
        }                                                                                          \
        if (lh_math_ge(point_name##_get_y(self), point_name##_get_y(max)))                         \
        {                                                                                          \
            return lh_bool_false;                                                                  \
        }                                                                                          \
        return lh_bool_true;                                                                       \
    }                                                                                              \
                                                                                                   \
    lh_void point_name##_init_empty(point_name##_t *self)                                          \
    {                                                                                              \
        point_name##_init(self, 0, 0);                                                             \
    }                                                                                              \
                                                                                                   \
    lh_bool_t point_name##_equals(const point_name##_t *self, const point_name##_t *other)         \
    {                                                                                              \
        return point_name##_eq(self, other);                                                       \
    }                                                                                              \
                                                                                                   \
    lh_bool_t point_name##_is_less(const point_name##_t *self, const point_name##_t *other)        \
    {                                                                                              \
        return lh_cast_static(lh_bool_t, !point_name##_is_at_least(self, other));                  \
    }                                                                                              \
                                                                                                   \
    lh_void point_name##_min(const point_name##_t *a, const point_name##_t *b,                     \
                             point_name##_t *out)                                                  \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        point_name##_t p;                                                                          \
        point_name##_init(lh_addr_of(p),                                                           \
                          lh_math_min(point_name##_get_x(a), point_name##_get_x(b)),               \
                          lh_math_min(point_name##_get_y(a), point_name##_get_y(b)));              \
        lh_ptr_deref(out) = p;                                                                     \
    }                                                                                              \
                                                                                                   \
    lh_void point_name##_max(const point_name##_t *a, const point_name##_t *b,                     \
                             point_name##_t *out)                                                  \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        point_name##_t p;                                                                          \
        point_name##_init(lh_addr_of(p),                                                           \
                          lh_math_max(point_name##_get_x(a), point_name##_get_x(b)),               \
                          lh_math_max(point_name##_get_y(a), point_name##_get_y(b)));              \
        lh_ptr_deref(out) = p;                                                                     \
    }                                                                                              \
                                                                                                   \
    lh_void point_name##_offset(const point_name##_t *self, scalar_type dx, scalar_type dy,        \
                                point_name##_t *out)                                               \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        point_name##_t p;                                                                          \
        point_name##_init(lh_addr_of(p), point_name##_get_x(self) + dx,                            \
                          point_name##_get_y(self) + dy);                                          \
        lh_ptr_deref(out) = p;                                                                     \
    }                                                                                              \
                                                                                                   \
    lh_bool_t point_name##_is_greater(const point_name##_t *self, const point_name##_t *other)     \
    {                                                                                              \
        return point_name##_is_less(other, self);                                                  \
    }                                                                                              \
                                                                                                   \
    lh_void point_name##_offset_size(const point_name##_t *self, const point_name##_t *size,       \
                                     point_name##_t *out)                                          \
    {                                                                                              \
        point_name##_offset(self, point_name##_get_x(size), point_name##_get_y(size), out);        \
    }

#endif /* LH_MATH_POINT_BODY_H */
