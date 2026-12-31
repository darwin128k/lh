/**
 * @file frect.c
 * @brief Implementation of lh/core/math/frect.h on ::lh_math_fscalar_t, and
 *        the conversions to and from the integer line.
 */

#include <lh/core/math/frect.h>

#include <lh/core/assert/runtime.h>

lh_math_fpoint_t *
lh_math_frect_get_origin_mut(lh_math_frect_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->origin);
}

const lh_math_fpoint_t *
lh_math_frect_get_origin(const lh_math_frect_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->origin);
}

lh_math_fsize_t *
lh_math_frect_get_size_mut(lh_math_frect_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->size);
}

const lh_math_fsize_t *
lh_math_frect_get_size(const lh_math_frect_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->size);
}

lh_void
lh_math_frect_set_origin(lh_math_frect_t *self, lh_math_fpoint_t origin)
{
    lh_ptr_deref(lh_math_frect_get_origin_mut(self)) = origin;
}

lh_void
lh_math_frect_set_size(lh_math_frect_t *self, lh_math_fsize_t size)
{
    lh_ptr_deref(lh_math_frect_get_size_mut(self)) = size;
}

lh_void
lh_math_frect_copy(const lh_math_frect_t *self, lh_math_frect_t *out)
{
    lh_math_frect_set_origin(out, lh_ptr_deref(lh_math_frect_get_origin(self)));
    lh_math_frect_set_size(out, lh_ptr_deref(lh_math_frect_get_size(self)));
}

lh_math_fscalar_t
lh_math_frect_get_x(const lh_math_frect_t *self)
{
    return lh_math_fpoint_get_x(lh_math_frect_get_origin(self));
}

lh_math_fscalar_t
lh_math_frect_get_y(const lh_math_frect_t *self)
{
    return lh_math_fpoint_get_y(lh_math_frect_get_origin(self));
}

lh_math_fscalar_t
lh_math_frect_get_width(const lh_math_frect_t *self)
{
    return lh_math_fsize_get_width(lh_math_frect_get_size(self));
}

lh_math_fscalar_t
lh_math_frect_get_height(const lh_math_frect_t *self)
{
    return lh_math_fsize_get_height(lh_math_frect_get_size(self));
}

lh_void
lh_math_frect_set_x(lh_math_frect_t *self, lh_math_fscalar_t x)
{
    lh_math_fpoint_set_x(lh_math_frect_get_origin_mut(self), x);
}

lh_void
lh_math_frect_set_y(lh_math_frect_t *self, lh_math_fscalar_t y)
{
    lh_math_fpoint_set_y(lh_math_frect_get_origin_mut(self), y);
}

lh_void
lh_math_frect_set_width(lh_math_frect_t *self, lh_math_fscalar_t width)
{
    lh_math_fsize_set_width(lh_math_frect_get_size_mut(self), width);
}

lh_void
lh_math_frect_set_height(lh_math_frect_t *self, lh_math_fscalar_t height)
{
    lh_math_fsize_set_height(lh_math_frect_get_size_mut(self), height);
}

lh_void
lh_math_frect_init_origin_size(lh_math_frect_t *self, lh_math_fpoint_t origin, lh_math_fsize_t size)
{
    lh_math_frect_set_origin(self, origin);
    lh_math_frect_set_size(self, size);
}

lh_void
lh_math_frect_init(lh_math_frect_t *self, lh_math_fscalar_t x, lh_math_fscalar_t y,
                   lh_math_fscalar_t width, lh_math_fscalar_t height)
{
    lh_math_fpoint_t origin;
    lh_math_fpoint_init(lh_addr_of(origin), x, y);
    lh_math_fsize_t size;
    lh_math_fsize_init(lh_addr_of(size), width, height);
    lh_math_frect_init_origin_size(self, origin, size);
}

lh_void
lh_math_frect_init_empty(lh_math_frect_t *self)
{
    lh_math_frect_init(self, lh_math_fscalar(0), lh_math_fscalar(0), lh_math_fscalar(0),
                       lh_math_fscalar(0));
}

lh_void
lh_math_frect_far(const lh_math_frect_t *self, lh_math_fpoint_t *out)
{
    lh_math_fpoint_offset_size(lh_math_frect_get_origin(self), lh_math_frect_get_size(self), out);
}

lh_bool_t
lh_math_frect_is_empty(const lh_math_frect_t *self)
{
    return lh_math_fsize_is_empty(lh_math_frect_get_size(self));
}

lh_bool_t
lh_math_frect_eq(const lh_math_frect_t *a, const lh_math_frect_t *b)
{
    return lh_math_fpoint_eq(lh_math_frect_get_origin(a), lh_math_frect_get_origin(b)) &&
           lh_math_fsize_eq(lh_math_frect_get_size(a), lh_math_frect_get_size(b));
}

lh_bool_t
lh_math_frect_equals(const lh_math_frect_t *self, const lh_math_frect_t *other)
{
    return lh_math_frect_eq(self, other);
}

lh_bool_t
lh_math_frect_is_at_least(const lh_math_frect_t *self, const lh_math_frect_t *minimum)
{
    const lh_math_fpoint_t *self_origin = lh_math_frect_get_origin(self);
    const lh_math_fpoint_t *minimum_origin = lh_math_frect_get_origin(minimum);

    if (!lh_math_fpoint_is_at_least(self_origin, minimum_origin))
    {
        return lh_bool_false;
    }
    if (lh_math_fpoint_is_greater(self_origin, minimum_origin))
    {
        return lh_bool_true;
    }
    return lh_math_fsize_is_at_least(lh_math_frect_get_size(self), lh_math_frect_get_size(minimum));
}

lh_bool_t
lh_math_frect_is_less(const lh_math_frect_t *self, const lh_math_frect_t *other)
{
    return lh_cast_static(lh_bool_t, !lh_math_frect_is_at_least(self, other));
}

lh_bool_t
lh_math_frect_is_greater(const lh_math_frect_t *self, const lh_math_frect_t *other)
{
    return lh_math_frect_is_less(other, self);
}

lh_bool_t
lh_math_frect_contains_point(const lh_math_frect_t *self, lh_math_fpoint_t point)
{
    if (lh_math_frect_is_empty(self))
    {
        return lh_bool_false;
    }
    lh_math_fpoint_t far;

    lh_math_frect_far(self, lh_addr_of(far));
    return lh_math_fpoint_in_extent(lh_addr_of(point), lh_math_frect_get_origin(self),
                                    lh_addr_of(far));
}

lh_void
lh_math_frect_origin_min(const lh_math_frect_t *a, const lh_math_frect_t *b, lh_math_fpoint_t *out)
{
    lh_math_fpoint_min(lh_math_frect_get_origin(a), lh_math_frect_get_origin(b), out);
}

lh_void
lh_math_frect_origin_max(const lh_math_frect_t *a, const lh_math_frect_t *b, lh_math_fpoint_t *out)
{
    lh_math_fpoint_max(lh_math_frect_get_origin(a), lh_math_frect_get_origin(b), out);
}

lh_void
lh_math_frect_far_min(const lh_math_frect_t *a, const lh_math_frect_t *b, lh_math_fpoint_t *out)
{
    lh_math_fpoint_t far_a;

    lh_math_frect_far(a, lh_addr_of(far_a));
    lh_math_fpoint_t far_b;

    lh_math_frect_far(b, lh_addr_of(far_b));
    lh_math_fpoint_min(lh_addr_of(far_a), lh_addr_of(far_b), out);
}

lh_void
lh_math_frect_far_max(const lh_math_frect_t *a, const lh_math_frect_t *b, lh_math_fpoint_t *out)
{
    lh_math_fpoint_t far_a;

    lh_math_frect_far(a, lh_addr_of(far_a));
    lh_math_fpoint_t far_b;

    lh_math_frect_far(b, lh_addr_of(far_b));
    lh_math_fpoint_max(lh_addr_of(far_a), lh_addr_of(far_b), out);
}

lh_void
lh_math_frect_offset(const lh_math_frect_t *self, lh_math_fscalar_t dx, lh_math_fscalar_t dy,
                     lh_math_frect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_fpoint_t point;

    lh_math_fpoint_offset(lh_math_frect_get_origin(self), dx, dy, lh_addr_of(point));
    lh_math_frect_t result;

    lh_math_frect_init_origin_size(lh_addr_of(result), point,
                                   lh_ptr_deref(lh_math_frect_get_size(self)));
    lh_ptr_deref(out) = result;
}

lh_void
lh_math_frect_inset(const lh_math_frect_t *self, lh_math_fscalar_t dx, lh_math_fscalar_t dy,
                    lh_math_frect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_fsize_t size;

    lh_math_fsize_inset(lh_math_frect_get_size(self), dx, dy, lh_addr_of(size));
    lh_math_fpoint_t point;

    lh_math_fpoint_offset(lh_math_frect_get_origin(self), dx, dy, lh_addr_of(point));
    lh_math_frect_t result;

    lh_math_frect_init_origin_size(lh_addr_of(result), point, size);
    lh_ptr_deref(out) = result;
}

lh_void
lh_math_frect_from_extent(const lh_math_fpoint_t *min, const lh_math_fpoint_t *max,
                          lh_math_frect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_fsize_t size;

    lh_math_fsize_from_extent(min, max, lh_addr_of(size));
    if (lh_math_fsize_is_empty(lh_addr_of(size)))
    {
        lh_math_frect_init_empty(out);
        return;
    }
    lh_math_frect_t result;
    lh_math_frect_init_origin_size(lh_addr_of(result), lh_ptr_deref(min), size);
    lh_ptr_deref(out) = result;
}

lh_void
lh_math_frect_from_min_max(lh_math_fscalar_t x_min, lh_math_fscalar_t y_min,
                           lh_math_fscalar_t x_max, lh_math_fscalar_t y_max, lh_math_frect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_fpoint_t min;

    lh_math_fpoint_init(lh_addr_of(min), x_min, y_min);
    lh_math_fpoint_t max;

    lh_math_fpoint_init(lh_addr_of(max), x_max, y_max);
    lh_math_frect_from_extent(lh_addr_of(min), lh_addr_of(max), out);
}

lh_void
lh_math_frect_intersection(const lh_math_frect_t *a, const lh_math_frect_t *b, lh_math_frect_t *out)
{
    lh_assert_runtime_ref(out);
    if (lh_math_frect_is_empty(a) || lh_math_frect_is_empty(b))
    {
        lh_math_frect_init_empty(out);
        return;
    }
    lh_math_fpoint_t origin;

    lh_math_frect_origin_max(a, b, lh_addr_of(origin));
    lh_math_fpoint_t far;

    lh_math_frect_far_min(a, b, lh_addr_of(far));
    lh_math_frect_from_extent(lh_addr_of(origin), lh_addr_of(far), out);
}

lh_void
lh_math_frect_union(const lh_math_frect_t *a, const lh_math_frect_t *b, lh_math_frect_t *out)
{
    lh_assert_runtime_ref(out);
    /* An empty `a` copies `b` as it is, so `b` is read before any check. */
    lh_assert_runtime_ref(b);
    if (lh_math_frect_is_empty(a))
    {
        lh_math_frect_copy(b, out);
        return;
    }
    if (lh_math_frect_is_empty(b))
    {
        lh_math_frect_copy(a, out);
        return;
    }
    lh_math_fpoint_t origin;

    lh_math_frect_origin_min(a, b, lh_addr_of(origin));
    lh_math_fpoint_t far;

    lh_math_frect_far_max(a, b, lh_addr_of(far));
    lh_math_frect_from_extent(lh_addr_of(origin), lh_addr_of(far), out);
}

lh_bool_t
lh_math_frect_intersects(const lh_math_frect_t *a, const lh_math_frect_t *b)
{
    lh_math_frect_t overlap;

    lh_math_frect_intersection(a, b, lh_addr_of(overlap));
    return !lh_math_frect_is_empty(lh_addr_of(overlap));
}

lh_bool_t
lh_math_frect_try_get_intersection(const lh_math_frect_t *a, const lh_math_frect_t *b,
                                   lh_math_frect_t *out)
{
    lh_math_frect_intersection(a, b, out);
    return !lh_math_frect_is_empty(out);
}

lh_usize_t
lh_math_frect_get_difference(const lh_math_frect_t *a, const lh_math_frect_t *b,
                             lh_math_frect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_frect_t src;
    lh_math_frect_copy(a, lh_addr_of(src));

    lh_math_frect_t overlap;
    if (!lh_math_frect_try_get_intersection(lh_addr_of(src), b, lh_addr_of(overlap)))
    {
        /* `b` takes nothing out of `src`: `src` is left, and an empty `src` leaves nothing. */
        if (lh_math_frect_is_empty(lh_addr_of(src)))
        {
            return 0U;
        }
        lh_math_frect_copy(lh_addr_of(src), out);
        return 1U;
    }

    lh_math_fpoint_t far_src;
    lh_math_frect_far(lh_addr_of(src), lh_addr_of(far_src));

    lh_math_fpoint_t far_overlap;
    lh_math_frect_far(lh_addr_of(overlap), lh_addr_of(far_overlap));

    lh_usize_t count = 0U;
    const lh_math_fscalar_t left = lh_math_frect_get_x(lh_addr_of(src));
    const lh_math_fscalar_t over_left = lh_math_frect_get_x(lh_addr_of(overlap));
    if (lh_math_gt(over_left, left))
    {
        lh_math_frect_from_min_max(left, lh_math_frect_get_y(lh_addr_of(src)), over_left,
                                   lh_math_fpoint_get_y(lh_addr_of(far_src)),
                                   lh_addr_of(out[count]));
        ++count;
    }

    const lh_math_fscalar_t right = lh_math_fpoint_get_x(lh_addr_of(far_src));
    const lh_math_fscalar_t over_right = lh_math_fpoint_get_x(lh_addr_of(far_overlap));
    if (lh_math_lt(over_right, right))
    {
        lh_math_frect_from_min_max(over_right, lh_math_frect_get_y(lh_addr_of(src)), right,
                                   lh_math_fpoint_get_y(lh_addr_of(far_src)),
                                   lh_addr_of(out[count]));
        ++count;
    }

    const lh_math_fscalar_t top = lh_math_frect_get_y(lh_addr_of(src));
    const lh_math_fscalar_t over_top = lh_math_frect_get_y(lh_addr_of(overlap));
    if (lh_math_gt(over_top, top))
    {
        lh_math_frect_from_min_max(over_left, top, over_right, over_top, lh_addr_of(out[count]));
        ++count;
    }

    const lh_math_fscalar_t bottom = lh_math_fpoint_get_y(lh_addr_of(far_src));
    const lh_math_fscalar_t over_bottom = lh_math_fpoint_get_y(lh_addr_of(far_overlap));
    if (lh_math_lt(over_bottom, bottom))
    {
        lh_math_frect_from_min_max(over_left, over_bottom, over_right, bottom,
                                   lh_addr_of(out[count]));
        ++count;
    }

    return count;
}

/* -- Conversions ----------------------------------------------------------- */

lh_void
lh_math_frect_to_rect(lh_math_frect_t self, lh_math_rect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_point_t point;

    lh_math_fpoint_to_point(lh_ptr_deref(lh_math_frect_get_origin(lh_addr_of(self))),
                            lh_addr_of(point));
    lh_math_rect_t r;

    lh_math_rect_set_origin(lh_addr_of(r), point);
    lh_math_size_t size;

    lh_math_fsize_to_size(lh_ptr_deref(lh_math_frect_get_size(lh_addr_of(self))), lh_addr_of(size));
    lh_math_rect_set_size(lh_addr_of(r), size);
    lh_ptr_deref(out) = r;
}

lh_void
lh_math_rect_to_frect(lh_math_rect_t self, lh_math_frect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_fpoint_t fpoint;

    lh_math_point_to_fpoint(lh_ptr_deref(lh_math_rect_get_origin(lh_addr_of(self))),
                            lh_addr_of(fpoint));
    lh_math_frect_t r;

    lh_math_frect_set_origin(lh_addr_of(r), fpoint);
    lh_math_fsize_t fsize;

    lh_math_size_to_fsize(lh_ptr_deref(lh_math_rect_get_size(lh_addr_of(self))), lh_addr_of(fsize));
    lh_math_frect_set_size(lh_addr_of(r), fsize);
    lh_ptr_deref(out) = r;
}
