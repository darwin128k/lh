/**
 * @file rect.c
 * @brief Implementation of lh/core/math/rect.h on ::lh_math_scalar_t.
 */

#include <lh/core/math/rect.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

lh_math_point_t *
lh_math_rect_get_origin_mut(lh_math_rect_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->origin);
}

const lh_math_point_t *
lh_math_rect_get_origin(const lh_math_rect_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->origin);
}

lh_math_size_t *
lh_math_rect_get_size_mut(lh_math_rect_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->size);
}

const lh_math_size_t *
lh_math_rect_get_size(const lh_math_rect_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->size);
}

lh_void
lh_math_rect_set_origin(lh_math_rect_t *self, lh_math_point_t origin)
{
    lh_ptr_deref(lh_math_rect_get_origin_mut(self)) = origin;
}

lh_void
lh_math_rect_set_size(lh_math_rect_t *self, lh_math_size_t size)
{
    lh_ptr_deref(lh_math_rect_get_size_mut(self)) = size;
}

lh_void
lh_math_rect_copy(const lh_math_rect_t *self, lh_math_rect_t *out)
{
    lh_math_rect_set_origin(out, lh_ptr_deref(lh_math_rect_get_origin(self)));
    lh_math_rect_set_size(out, lh_ptr_deref(lh_math_rect_get_size(self)));
}

lh_math_scalar_t
lh_math_rect_get_x(const lh_math_rect_t *self)
{
    return lh_math_point_get_x(lh_math_rect_get_origin(self));
}

lh_math_scalar_t
lh_math_rect_get_y(const lh_math_rect_t *self)
{
    return lh_math_point_get_y(lh_math_rect_get_origin(self));
}

lh_math_scalar_t
lh_math_rect_get_width(const lh_math_rect_t *self)
{
    return lh_math_size_get_width(lh_math_rect_get_size(self));
}

lh_math_scalar_t
lh_math_rect_get_height(const lh_math_rect_t *self)
{
    return lh_math_size_get_height(lh_math_rect_get_size(self));
}

lh_void
lh_math_rect_set_x(lh_math_rect_t *self, lh_math_scalar_t x)
{
    lh_math_point_set_x(lh_math_rect_get_origin_mut(self), x);
}

lh_void
lh_math_rect_set_y(lh_math_rect_t *self, lh_math_scalar_t y)
{
    lh_math_point_set_y(lh_math_rect_get_origin_mut(self), y);
}

lh_void
lh_math_rect_set_width(lh_math_rect_t *self, lh_math_scalar_t width)
{
    lh_math_size_set_width(lh_math_rect_get_size_mut(self), width);
}

lh_void
lh_math_rect_set_height(lh_math_rect_t *self, lh_math_scalar_t height)
{
    lh_math_size_set_height(lh_math_rect_get_size_mut(self), height);
}

lh_void
lh_math_rect_init_origin_size(lh_math_rect_t *self, lh_math_point_t origin, lh_math_size_t size)
{
    lh_math_rect_set_origin(self, origin);
    lh_math_rect_set_size(self, size);
}

lh_void
lh_math_rect_init(lh_math_rect_t *self, lh_math_scalar_t x, lh_math_scalar_t y,
                  lh_math_scalar_t width, lh_math_scalar_t height)
{
    lh_math_point_t origin;
    lh_math_point_init(lh_addr_of(origin), x, y);
    lh_math_size_t size;
    lh_math_size_init(lh_addr_of(size), width, height);
    lh_math_rect_init_origin_size(self, origin, size);
}

lh_void
lh_math_rect_init_empty(lh_math_rect_t *self)
{
    lh_math_rect_init(self, 0, 0, 0, 0);
}

lh_void
lh_math_rect_far(const lh_math_rect_t *self, lh_math_point_t *out)
{
    lh_math_point_offset_size(lh_math_rect_get_origin(self), lh_math_rect_get_size(self), out);
}

lh_bool_t
lh_math_rect_is_empty(const lh_math_rect_t *self)
{
    return lh_math_size_is_empty(lh_math_rect_get_size(self));
}

lh_bool_t
lh_math_rect_eq(const lh_math_rect_t *a, const lh_math_rect_t *b)
{
    lh_assert_runtime_ref(a);
    lh_assert_runtime_ref(b);
    lh_return_if(a == b, lh_bool_true);
    return lh_math_point_eq(lh_math_rect_get_origin(a), lh_math_rect_get_origin(b)) &&
           lh_math_size_eq(lh_math_rect_get_size(a), lh_math_rect_get_size(b));
}

lh_bool_t
lh_math_rect_equals(const lh_math_rect_t *self, const lh_math_rect_t *other)
{
    return lh_math_rect_eq(self, other);
}

lh_bool_t
lh_math_rect_is_at_least(const lh_math_rect_t *self, const lh_math_rect_t *minimum)
{
    const lh_math_point_t *self_origin = lh_math_rect_get_origin(self);
    const lh_math_point_t *minimum_origin = lh_math_rect_get_origin(minimum);

    if (!lh_math_point_is_at_least(self_origin, minimum_origin))
    {
        return lh_bool_false;
    }
    if (lh_math_point_is_greater(self_origin, minimum_origin))
    {
        return lh_bool_true;
    }
    return lh_math_size_is_at_least(lh_math_rect_get_size(self), lh_math_rect_get_size(minimum));
}

lh_bool_t
lh_math_rect_is_less(const lh_math_rect_t *self, const lh_math_rect_t *other)
{
    return lh_cast_static(lh_bool_t, !lh_math_rect_is_at_least(self, other));
}

lh_bool_t
lh_math_rect_is_greater(const lh_math_rect_t *self, const lh_math_rect_t *other)
{
    return lh_math_rect_is_less(other, self);
}

lh_bool_t
lh_math_rect_contains_point(const lh_math_rect_t *self, lh_math_point_t point)
{
    if (lh_math_rect_is_empty(self))
    {
        return lh_bool_false;
    }
    lh_math_point_t far;

    lh_math_rect_far(self, lh_addr_of(far));
    return lh_math_point_in_extent(lh_addr_of(point), lh_math_rect_get_origin(self),
                                   lh_addr_of(far));
}

lh_void
lh_math_rect_origin_min(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_point_t *out)
{
    lh_math_point_min(lh_math_rect_get_origin(a), lh_math_rect_get_origin(b), out);
}

lh_void
lh_math_rect_origin_max(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_point_t *out)
{
    lh_math_point_max(lh_math_rect_get_origin(a), lh_math_rect_get_origin(b), out);
}

lh_void
lh_math_rect_far_min(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_point_t *out)
{
    lh_math_point_t far_a;

    lh_math_rect_far(a, lh_addr_of(far_a));
    lh_math_point_t far_b;

    lh_math_rect_far(b, lh_addr_of(far_b));
    lh_math_point_min(lh_addr_of(far_a), lh_addr_of(far_b), out);
}

lh_void
lh_math_rect_far_max(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_point_t *out)
{
    lh_math_point_t far_a;

    lh_math_rect_far(a, lh_addr_of(far_a));
    lh_math_point_t far_b;

    lh_math_rect_far(b, lh_addr_of(far_b));
    lh_math_point_max(lh_addr_of(far_a), lh_addr_of(far_b), out);
}

lh_void
lh_math_rect_offset(const lh_math_rect_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy,
                    lh_math_rect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_point_t point;

    lh_math_point_offset(lh_math_rect_get_origin(self), dx, dy, lh_addr_of(point));
    lh_math_rect_t result;

    lh_math_rect_init_origin_size(lh_addr_of(result), point,
                                  lh_ptr_deref(lh_math_rect_get_size(self)));
    lh_ptr_deref(out) = result;
}

lh_void
lh_math_rect_inset(const lh_math_rect_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy,
                   lh_math_rect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_size_t size;

    lh_math_size_inset(lh_math_rect_get_size(self), dx, dy, lh_addr_of(size));
    lh_math_point_t point;

    lh_math_point_offset(lh_math_rect_get_origin(self), dx, dy, lh_addr_of(point));
    lh_math_rect_t result;

    lh_math_rect_init_origin_size(lh_addr_of(result), point, size);
    lh_ptr_deref(out) = result;
}

lh_void
lh_math_rect_from_extent(const lh_math_point_t *min, const lh_math_point_t *max,
                         lh_math_rect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_size_t size;

    lh_math_size_from_extent(min, max, lh_addr_of(size));
    if (lh_math_size_is_empty(lh_addr_of(size)))
    {
        lh_math_rect_init_empty(out);
        return;
    }
    lh_math_rect_t result;
    lh_math_rect_init_origin_size(lh_addr_of(result), lh_ptr_deref(min), size);
    lh_ptr_deref(out) = result;
}

lh_void
lh_math_rect_from_min_max(lh_math_scalar_t x_min, lh_math_scalar_t y_min, lh_math_scalar_t x_max,
                          lh_math_scalar_t y_max, lh_math_rect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_point_t min;

    lh_math_point_init(lh_addr_of(min), x_min, y_min);
    lh_math_point_t max;

    lh_math_point_init(lh_addr_of(max), x_max, y_max);
    lh_math_rect_from_extent(lh_addr_of(min), lh_addr_of(max), out);
}

lh_bool_t
lh_math_rect_intersects(const lh_math_rect_t *a, const lh_math_rect_t *b)
{
    const lh_math_scalar_t aw = lh_math_rect_get_width(a);
    const lh_math_scalar_t ah = lh_math_rect_get_height(a);
    const lh_math_scalar_t bw = lh_math_rect_get_width(b);
    const lh_math_scalar_t bh = lh_math_rect_get_height(b);
    if (aw <= 0 || ah <= 0 || bw <= 0 || bh <= 0)
    {
        return lh_bool_false;
    }
    const lh_math_scalar_t ax = lh_math_rect_get_x(a);
    const lh_math_scalar_t bx = lh_math_rect_get_x(b);
    if (ax >= bx + bw || bx >= ax + aw)
    {
        return lh_bool_false;
    }
    const lh_math_scalar_t ay = lh_math_rect_get_y(a);
    const lh_math_scalar_t by = lh_math_rect_get_y(b);
    return ay < by + bh && by < ay + ah;
}

lh_bool_t
lh_math_rect_try_get_intersection(const lh_math_rect_t *a, const lh_math_rect_t *b,
                                  lh_math_rect_t *out)
{
    lh_assert_runtime_ref(out);
    if (lh_math_rect_is_empty(a) || lh_math_rect_is_empty(b))
    {
        lh_math_rect_init_empty(out);
        return lh_bool_false;
    }
    const lh_math_scalar_t ax = lh_math_rect_get_x(a);
    const lh_math_scalar_t bx = lh_math_rect_get_x(b);
    const lh_math_scalar_t x0 = lh_math_max(ax, bx);
    const lh_math_scalar_t x1 =
        lh_math_min(ax + lh_math_rect_get_width(a), bx + lh_math_rect_get_width(b));
    const lh_math_scalar_t rw = x1 - x0;
    if (rw <= 0)
    {
        lh_math_rect_init_empty(out);
        return lh_bool_false;
    }
    const lh_math_scalar_t ay = lh_math_rect_get_y(a);
    const lh_math_scalar_t by = lh_math_rect_get_y(b);
    const lh_math_scalar_t y0 = lh_math_max(ay, by);
    const lh_math_scalar_t y1 =
        lh_math_min(ay + lh_math_rect_get_height(a), by + lh_math_rect_get_height(b));
    const lh_math_scalar_t rh = y1 - y0;
    if (rh <= 0)
    {
        lh_math_rect_init_empty(out);
        return lh_bool_false;
    }
    lh_math_rect_init(out, x0, y0, rw, rh);
    return lh_bool_true;
}

lh_void
lh_math_rect_intersection(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_rect_t *out)
{
    lh_math_rect_try_get_intersection(a, b, out);
}

lh_void
lh_math_rect_union(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_rect_t *out)
{
    lh_assert_runtime_ref(out);
    /* An empty `a` copies `b` as it is, so `b` is read before any check. */
    lh_assert_runtime_ref(b);
    if (lh_math_rect_is_empty(a))
    {
        lh_math_rect_copy(b, out);
        return;
    }
    if (lh_math_rect_is_empty(b))
    {
        lh_math_rect_copy(a, out);
        return;
    }
    lh_math_point_t origin;

    lh_math_rect_origin_min(a, b, lh_addr_of(origin));
    lh_math_point_t far;

    lh_math_rect_far_max(a, b, lh_addr_of(far));
    lh_math_rect_from_extent(lh_addr_of(origin), lh_addr_of(far), out);
}

lh_usize_t
lh_math_rect_get_difference(const lh_math_rect_t *a, const lh_math_rect_t *b, lh_math_rect_t *out)
{
    lh_assert_runtime_ref(out);
    lh_math_rect_t src;
    lh_math_rect_copy(a, lh_addr_of(src));

    lh_math_rect_t overlap;
    if (!lh_math_rect_try_get_intersection(lh_addr_of(src), b, lh_addr_of(overlap)))
    {
        /* `b` takes nothing out of `src`: `src` is left, and an empty `src` leaves nothing. */
        if (lh_math_rect_is_empty(lh_addr_of(src)))
        {
            return 0U;
        }
        lh_math_rect_copy(lh_addr_of(src), out);
        return 1U;
    }

    lh_math_point_t far_src;
    lh_math_rect_far(lh_addr_of(src), lh_addr_of(far_src));

    lh_math_point_t far_overlap;
    lh_math_rect_far(lh_addr_of(overlap), lh_addr_of(far_overlap));

    lh_usize_t count = 0U;
    const lh_math_scalar_t left = lh_math_rect_get_x(lh_addr_of(src));
    const lh_math_scalar_t over_left = lh_math_rect_get_x(lh_addr_of(overlap));
    if (lh_math_gt(over_left, left))
    {
        lh_math_rect_from_min_max(left, lh_math_rect_get_y(lh_addr_of(src)), over_left,
                                  lh_math_point_get_y(lh_addr_of(far_src)), lh_addr_of(out[count]));
        ++count;
    }

    const lh_math_scalar_t right = lh_math_point_get_x(lh_addr_of(far_src));
    const lh_math_scalar_t over_right = lh_math_point_get_x(lh_addr_of(far_overlap));
    if (lh_math_lt(over_right, right))
    {
        lh_math_rect_from_min_max(over_right, lh_math_rect_get_y(lh_addr_of(src)), right,
                                  lh_math_point_get_y(lh_addr_of(far_src)), lh_addr_of(out[count]));
        ++count;
    }

    const lh_math_scalar_t top = lh_math_rect_get_y(lh_addr_of(src));
    const lh_math_scalar_t over_top = lh_math_rect_get_y(lh_addr_of(overlap));
    if (lh_math_gt(over_top, top))
    {
        lh_math_rect_from_min_max(over_left, top, over_right, over_top, lh_addr_of(out[count]));
        ++count;
    }

    const lh_math_scalar_t bottom = lh_math_point_get_y(lh_addr_of(far_src));
    const lh_math_scalar_t over_bottom = lh_math_point_get_y(lh_addr_of(far_overlap));
    if (lh_math_lt(over_bottom, bottom))
    {
        lh_math_rect_from_min_max(over_left, over_bottom, over_right, bottom,
                                  lh_addr_of(out[count]));
        ++count;
    }

    return count;
}
