/**
 * @file body.h
 * @brief The one implementation of a 2D rectangle, for any scalar.
 *
 * A rectangle is an origin point and a size of its line (::lh_math_rect_fields).
 * The integer line instantiates this body in lh/core/math/rect.c, the
 * fractional line in lh/core/math/frect.c; the declarations and their
 * documentation stay in each line's header. Empty rectangles follow the
 * line's `size_name##_is_empty` on the embedded size.
 */

#ifndef LH_MATH_RECT_BODY_H
#define LH_MATH_RECT_BODY_H

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

/**
 * @def lh_math_rect_body(rect_name, point_name, size_name, scalar_type)
 * @brief Define every function of the rect API for one line.
 *
 * Expands to function definitions; write it once at file scope of the
 * line's `.c`, after the line's header, with no trailing semicolon.
 */
#define lh_math_rect_body(rect_name, point_name, size_name, scalar_type)                           \
    point_name##_t *rect_name##_get_origin_mut(rect_name##_t *self)                                \
    {                                                                                              \
        lh_assert_runtime_ref(self);                                                               \
        return lh_addr_of(self->origin);                                                           \
    }                                                                                              \
                                                                                                   \
    const point_name##_t *rect_name##_get_origin(const rect_name##_t *self)                        \
    {                                                                                              \
        lh_assert_runtime_ref(self);                                                               \
        return lh_addr_of(self->origin);                                                           \
    }                                                                                              \
                                                                                                   \
    size_name##_t *rect_name##_get_size_mut(rect_name##_t *self)                                   \
    {                                                                                              \
        lh_assert_runtime_ref(self);                                                               \
        return lh_addr_of(self->size);                                                             \
    }                                                                                              \
                                                                                                   \
    const size_name##_t *rect_name##_get_size(const rect_name##_t *self)                           \
    {                                                                                              \
        lh_assert_runtime_ref(self);                                                               \
        return lh_addr_of(self->size);                                                             \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_set_origin(rect_name##_t *self, point_name##_t origin)                     \
    {                                                                                              \
        lh_ptr_deref(rect_name##_get_origin_mut(self)) = origin;                                   \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_set_size(rect_name##_t *self, size_name##_t size)                          \
    {                                                                                              \
        lh_ptr_deref(rect_name##_get_size_mut(self)) = size;                                       \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_copy(const rect_name##_t *self, rect_name##_t *out)                        \
    {                                                                                              \
        rect_name##_set_origin(out, lh_ptr_deref(rect_name##_get_origin(self)));                   \
        rect_name##_set_size(out, lh_ptr_deref(rect_name##_get_size(self)));                       \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_far(const rect_name##_t *self, point_name##_t *out)                        \
    {                                                                                              \
        point_name##_offset_size(rect_name##_get_origin(self), rect_name##_get_size(self), out);   \
    }                                                                                              \
                                                                                                   \
    lh_bool_t rect_name##_is_empty(const rect_name##_t *self)                                      \
    {                                                                                              \
        return size_name##_is_empty(rect_name##_get_size(self));                                   \
    }                                                                                              \
                                                                                                   \
    lh_bool_t rect_name##_eq(const rect_name##_t *a, const rect_name##_t *b)                       \
    {                                                                                              \
        lh_return_if(a == b, lh_bool_true);                                                        \
        return point_name##_eq(rect_name##_get_origin(a), rect_name##_get_origin(b)) &&            \
               size_name##_eq(rect_name##_get_size(a), rect_name##_get_size(b));                   \
    }                                                                                              \
                                                                                                   \
    lh_bool_t rect_name##_is_at_least(const rect_name##_t *self, const rect_name##_t *minimum)     \
    {                                                                                              \
        const point_name##_t *self_origin = rect_name##_get_origin(self);                          \
        const point_name##_t *minimum_origin = rect_name##_get_origin(minimum);                    \
                                                                                                   \
        if (!point_name##_is_at_least(self_origin, minimum_origin))                                \
        {                                                                                          \
            return lh_bool_false;                                                                  \
        }                                                                                          \
        if (point_name##_is_greater(self_origin, minimum_origin))                                  \
        {                                                                                          \
            return lh_bool_true;                                                                   \
        }                                                                                          \
        return size_name##_is_at_least(rect_name##_get_size(self), rect_name##_get_size(minimum)); \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_origin_min(const rect_name##_t *a, const rect_name##_t *b,                 \
                                   point_name##_t *out)                                            \
    {                                                                                              \
        point_name##_min(rect_name##_get_origin(a), rect_name##_get_origin(b), out);               \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_origin_max(const rect_name##_t *a, const rect_name##_t *b,                 \
                                   point_name##_t *out)                                            \
    {                                                                                              \
        point_name##_max(rect_name##_get_origin(a), rect_name##_get_origin(b), out);               \
    }                                                                                              \
                                                                                                   \
    scalar_type rect_name##_get_x(const rect_name##_t *self)                                       \
    {                                                                                              \
        return point_name##_get_x(rect_name##_get_origin(self));                                   \
    }                                                                                              \
                                                                                                   \
    scalar_type rect_name##_get_y(const rect_name##_t *self)                                       \
    {                                                                                              \
        return point_name##_get_y(rect_name##_get_origin(self));                                   \
    }                                                                                              \
                                                                                                   \
    scalar_type rect_name##_get_width(const rect_name##_t *self)                                   \
    {                                                                                              \
        return size_name##_get_width(rect_name##_get_size(self));                                  \
    }                                                                                              \
                                                                                                   \
    scalar_type rect_name##_get_height(const rect_name##_t *self)                                  \
    {                                                                                              \
        return size_name##_get_height(rect_name##_get_size(self));                                 \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_set_x(rect_name##_t *self, scalar_type x)                                  \
    {                                                                                              \
        point_name##_set_x(rect_name##_get_origin_mut(self), x);                                   \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_set_y(rect_name##_t *self, scalar_type y)                                  \
    {                                                                                              \
        point_name##_set_y(rect_name##_get_origin_mut(self), y);                                   \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_set_width(rect_name##_t *self, scalar_type width)                          \
    {                                                                                              \
        size_name##_set_width(rect_name##_get_size_mut(self), width);                              \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_set_height(rect_name##_t *self, scalar_type height)                        \
    {                                                                                              \
        size_name##_set_height(rect_name##_get_size_mut(self), height);                            \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_init_origin_size(rect_name##_t *self, point_name##_t origin,               \
                                         size_name##_t size)                                       \
    {                                                                                              \
        rect_name##_set_origin(self, origin);                                                      \
        rect_name##_set_size(self, size);                                                          \
    }                                                                                              \
                                                                                                   \
    lh_bool_t rect_name##_contains_point(const rect_name##_t *self, point_name##_t point)          \
    {                                                                                              \
        if (rect_name##_is_empty(self))                                                            \
        {                                                                                          \
            return lh_bool_false;                                                                  \
        }                                                                                          \
        point_name##_t far;                                                                        \
                                                                                                   \
        rect_name##_far(self, lh_addr_of(far));                                                    \
        return point_name##_in_extent(lh_addr_of(point), rect_name##_get_origin(self),             \
                                      lh_addr_of(far));                                            \
    }                                                                                              \
                                                                                                   \
    lh_bool_t rect_name##_equals(const rect_name##_t *self, const rect_name##_t *other)            \
    {                                                                                              \
        return rect_name##_eq(self, other);                                                        \
    }                                                                                              \
                                                                                                   \
    lh_bool_t rect_name##_is_less(const rect_name##_t *self, const rect_name##_t *other)           \
    {                                                                                              \
        return lh_cast_static(lh_bool_t, !rect_name##_is_at_least(self, other));                   \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_far_min(const rect_name##_t *a, const rect_name##_t *b,                    \
                                point_name##_t *out)                                               \
    {                                                                                              \
        point_name##_t far_a;                                                                      \
                                                                                                   \
        rect_name##_far(a, lh_addr_of(far_a));                                                     \
        point_name##_t far_b;                                                                      \
                                                                                                   \
        rect_name##_far(b, lh_addr_of(far_b));                                                     \
        point_name##_min(lh_addr_of(far_a), lh_addr_of(far_b), out);                               \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_far_max(const rect_name##_t *a, const rect_name##_t *b,                    \
                                point_name##_t *out)                                               \
    {                                                                                              \
        point_name##_t far_a;                                                                      \
                                                                                                   \
        rect_name##_far(a, lh_addr_of(far_a));                                                     \
        point_name##_t far_b;                                                                      \
                                                                                                   \
        rect_name##_far(b, lh_addr_of(far_b));                                                     \
        point_name##_max(lh_addr_of(far_a), lh_addr_of(far_b), out);                               \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_init(rect_name##_t *self, scalar_type x, scalar_type y, scalar_type width, \
                             scalar_type height)                                                   \
    {                                                                                              \
        point_name##_t origin;                                                                     \
        point_name##_init(lh_addr_of(origin), x, y);                                               \
        size_name##_t size;                                                                        \
        size_name##_init(lh_addr_of(size), width, height);                                         \
        rect_name##_init_origin_size(self, origin, size);                                          \
    }                                                                                              \
                                                                                                   \
    lh_bool_t rect_name##_is_greater(const rect_name##_t *self, const rect_name##_t *other)        \
    {                                                                                              \
        return rect_name##_is_less(other, self);                                                   \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_offset(const rect_name##_t *self, scalar_type dx, scalar_type dy,          \
                               rect_name##_t *out)                                                 \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        point_name##_t point;                                                                      \
                                                                                                   \
        point_name##_offset(rect_name##_get_origin(self), dx, dy, lh_addr_of(point));              \
        rect_name##_t result;                                                                      \
                                                                                                   \
        rect_name##_init_origin_size(lh_addr_of(result), point,                                    \
                                     lh_ptr_deref(rect_name##_get_size(self)));                    \
        lh_ptr_deref(out) = result;                                                                \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_inset(const rect_name##_t *self, scalar_type dx, scalar_type dy,           \
                              rect_name##_t *out)                                                  \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        size_name##_t size;                                                                        \
                                                                                                   \
        size_name##_inset(rect_name##_get_size(self), dx, dy, lh_addr_of(size));                   \
        point_name##_t point;                                                                      \
                                                                                                   \
        point_name##_offset(rect_name##_get_origin(self), dx, dy, lh_addr_of(point));              \
        rect_name##_t result;                                                                      \
                                                                                                   \
        rect_name##_init_origin_size(lh_addr_of(result), point, size);                             \
        lh_ptr_deref(out) = result;                                                                \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_init_empty(rect_name##_t *self)                                            \
    {                                                                                              \
        rect_name##_init(self, 0, 0, 0, 0);                                                        \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_from_extent(const point_name##_t *min, const point_name##_t *max,          \
                                    rect_name##_t *out)                                            \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        size_name##_t size;                                                                        \
                                                                                                   \
        size_name##_from_extent(min, max, lh_addr_of(size));                                       \
        if (size_name##_is_empty(lh_addr_of(size)))                                                \
        {                                                                                          \
            rect_name##_t _lh_tmp;                                                                 \
            rect_name##_init_empty(lh_addr_of(_lh_tmp));                                           \
            lh_ptr_deref(out) = _lh_tmp;                                                           \
            return;                                                                                \
        }                                                                                          \
        rect_name##_t result;                                                                      \
        rect_name##_init_origin_size(lh_addr_of(result), lh_ptr_deref(min), size);                 \
        lh_ptr_deref(out) = result;                                                                \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_from_min_max(scalar_type x_min, scalar_type y_min, scalar_type x_max,      \
                                     scalar_type y_max, rect_name##_t *out)                        \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        point_name##_t min;                                                                        \
                                                                                                   \
        point_name##_init(lh_addr_of(min), x_min, y_min);                                          \
        point_name##_t max;                                                                        \
                                                                                                   \
        point_name##_init(lh_addr_of(max), x_max, y_max);                                          \
        rect_name##_from_extent(lh_addr_of(min), lh_addr_of(max), out);                            \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_intersection(const rect_name##_t *a, const rect_name##_t *b,               \
                                     rect_name##_t *out)                                           \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        if (rect_name##_is_empty(a) || rect_name##_is_empty(b))                                    \
        {                                                                                          \
            rect_name##_t _lh_tmp;                                                                 \
            rect_name##_init_empty(lh_addr_of(_lh_tmp));                                           \
            lh_ptr_deref(out) = _lh_tmp;                                                           \
            return;                                                                                \
        }                                                                                          \
        point_name##_t origin;                                                                     \
                                                                                                   \
        rect_name##_origin_max(a, b, lh_addr_of(origin));                                          \
        point_name##_t far;                                                                        \
                                                                                                   \
        rect_name##_far_min(a, b, lh_addr_of(far));                                                \
        rect_name##_from_extent(lh_addr_of(origin), lh_addr_of(far), out);                         \
    }                                                                                              \
                                                                                                   \
    lh_void rect_name##_union(const rect_name##_t *a, const rect_name##_t *b, rect_name##_t *out)  \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        /* An empty `a` copies `b` as it is, so `b` is read before any check. */                   \
        lh_assert_runtime_ref(b);                                                                  \
        if (rect_name##_is_empty(a))                                                               \
        {                                                                                          \
            lh_ptr_deref(out) = lh_ptr_deref(b);                                                   \
            return;                                                                                \
        }                                                                                          \
        if (rect_name##_is_empty(b))                                                               \
        {                                                                                          \
            lh_ptr_deref(out) = lh_ptr_deref(a);                                                   \
            return;                                                                                \
        }                                                                                          \
        point_name##_t origin;                                                                     \
                                                                                                   \
        rect_name##_origin_min(a, b, lh_addr_of(origin));                                          \
        point_name##_t far;                                                                        \
                                                                                                   \
        rect_name##_far_max(a, b, lh_addr_of(far));                                                \
        rect_name##_from_extent(lh_addr_of(origin), lh_addr_of(far), out);                         \
    }                                                                                              \
                                                                                                   \
    lh_bool_t rect_name##_intersects(const rect_name##_t *a, const rect_name##_t *b)               \
    {                                                                                              \
        rect_name##_t overlap;                                                                     \
                                                                                                   \
        rect_name##_intersection(a, b, lh_addr_of(overlap));                                       \
        return !rect_name##_is_empty(lh_addr_of(overlap));                                         \
    }                                                                                              \
                                                                                                   \
    lh_bool_t rect_name##_try_get_intersection(const rect_name##_t *a, const rect_name##_t *b,     \
                                               rect_name##_t *out)                                 \
    {                                                                                              \
        rect_name##_intersection(a, b, out);                                                       \
        return !rect_name##_is_empty(out);                                                         \
    }                                                                                              \
                                                                                                   \
    lh_usize_t rect_name##_get_difference(const rect_name##_t *a, const rect_name##_t *b,          \
                                          rect_name##_t *out)                                      \
    {                                                                                              \
        lh_assert_runtime_ref(out);                                                                \
        rect_name##_t overlap;                                                                     \
                                                                                                   \
        if (!rect_name##_try_get_intersection(a, b, lh_addr_of(overlap)))                          \
        {                                                                                          \
            /* `b` takes nothing out of `a`: `a` is left, and an empty `a` leaves nothing. */      \
            if (rect_name##_is_empty(a))                                                           \
            {                                                                                      \
                return 0U;                                                                         \
            }                                                                                      \
            lh_ptr_deref(out) = lh_ptr_deref(a);                                                   \
            return 1U;                                                                             \
        }                                                                                          \
        point_name##_t far_a;                                                                      \
                                                                                                   \
        rect_name##_far(a, lh_addr_of(far_a));                                                     \
        point_name##_t far_overlap;                                                                \
                                                                                                   \
        rect_name##_far(lh_addr_of(overlap), lh_addr_of(far_overlap));                             \
        lh_usize_t count = 0U;                                                                     \
        const scalar_type left = rect_name##_get_x(a);                                             \
        const scalar_type over_left = rect_name##_get_x(lh_addr_of(overlap));                      \
        if (over_left > left)                                                                      \
        {                                                                                          \
            rect_name##_from_min_max(left, rect_name##_get_y(a), over_left,                        \
                                     point_name##_get_y(lh_addr_of(far_a)),                        \
                                     lh_addr_of(out[count]));                                      \
            ++count;                                                                               \
        }                                                                                          \
        const scalar_type right = point_name##_get_x(lh_addr_of(far_a));                           \
        const scalar_type over_right = point_name##_get_x(lh_addr_of(far_overlap));                \
        if (over_right < right)                                                                    \
        {                                                                                          \
            rect_name##_from_min_max(over_right, rect_name##_get_y(a), right,                      \
                                     point_name##_get_y(lh_addr_of(far_a)),                        \
                                     lh_addr_of(out[count]));                                      \
            ++count;                                                                               \
        }                                                                                          \
        const scalar_type top = rect_name##_get_y(a);                                              \
        const scalar_type over_top = rect_name##_get_y(lh_addr_of(overlap));                       \
        if (over_top > top)                                                                        \
        {                                                                                          \
            rect_name##_from_min_max(over_left, top, over_right, over_top,                         \
                                     lh_addr_of(out[count]));                                      \
            ++count;                                                                               \
        }                                                                                          \
        const scalar_type bottom = point_name##_get_y(lh_addr_of(far_a));                          \
        const scalar_type over_bottom = point_name##_get_y(lh_addr_of(far_overlap));               \
        if (over_bottom < bottom)                                                                  \
        {                                                                                          \
            rect_name##_from_min_max(over_left, over_bottom, over_right, bottom,                   \
                                     lh_addr_of(out[count]));                                      \
            ++count;                                                                               \
        }                                                                                          \
        return count;                                                                              \
    }

#endif /* LH_MATH_RECT_BODY_H */
