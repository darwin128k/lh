/**
 * @file damage.c
 * @brief Non-owning frame damage journal.
 */

#include <lh/core/draw/damage.h>

#include <lh/core/assert/runtime.h>

const lh_math_rect_t *
lh_draw_damage_get_rects(const lh_draw_damage_t *self)
{
    lh_assert_runtime_ref(self);
    return self->rects;
}

lh_math_rect_t *
lh_draw_damage_get_rects_mut(lh_draw_damage_t *self)
{
    lh_assert_runtime_ref(self);
    return self->rects;
}

lh_void
lh_draw_damage_set_rects(lh_draw_damage_t *self, lh_math_rect_t *rects)
{
    lh_assert_runtime_ref(self);
    self->rects = rects;
}

lh_usize_t
lh_draw_damage_get_capacity(const lh_draw_damage_t *self)
{
    lh_assert_runtime_ref(self);
    return self->capacity;
}

lh_void
lh_draw_damage_set_capacity(lh_draw_damage_t *self, lh_usize_t capacity)
{
    lh_assert_runtime_ref(self);
    self->capacity = capacity;
}

lh_usize_t
lh_draw_damage_get_count(const lh_draw_damage_t *self)
{
    lh_assert_runtime_ref(self);
    return self->count;
}

lh_void
lh_draw_damage_set_count(lh_draw_damage_t *self, lh_usize_t count)
{
    lh_assert_runtime_ref(self);
    self->count = count;
}

const lh_math_rect_t *
lh_draw_damage_get_bounds(const lh_draw_damage_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->bounds);
}

lh_math_rect_t *
lh_draw_damage_get_bounds_mut(lh_draw_damage_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->bounds);
}

lh_void
lh_draw_damage_set_bounds(lh_draw_damage_t *self, const lh_math_rect_t *bounds)
{
    lh_math_rect_copy(bounds, lh_draw_damage_get_bounds_mut(self));
}

lh_void
lh_draw_damage_init(lh_draw_damage_t *self, lh_math_rect_t *rects, lh_usize_t capacity,
                    const lh_math_rect_t *bounds)
{
    lh_draw_damage_set_rects(self, rects);
    lh_draw_damage_set_capacity(self, capacity);
    lh_draw_damage_set_count(self, 0U);
    lh_draw_damage_set_bounds(self, bounds);
}

lh_void
lh_draw_damage_clear(lh_draw_damage_t *self)
{
    lh_draw_damage_set_count(self, 0U);
}

lh_bool_t
lh_draw_damage_is_empty(const lh_draw_damage_t *self)
{
    return lh_math_eq(lh_draw_damage_get_count(self), 0U);
}

lh_bool_t
lh_draw_damage_is_full_frame(const lh_draw_damage_t *self)
{
    if (!lh_math_eq(lh_draw_damage_get_count(self), 1U))
    {
        return lh_bool_false;
    }
    return lh_math_rect_eq(lh_draw_damage_get_rects(self), lh_draw_damage_get_bounds(self));
}

lh_void
lh_draw_damage_mark_full(lh_draw_damage_t *self)
{
    if (lh_math_eq(lh_draw_damage_get_capacity(self), 0U) ||
        lh_math_rect_is_empty(lh_draw_damage_get_bounds(self)))
    {
        lh_draw_damage_clear(self);
        return;
    }
    lh_math_rect_copy(lh_draw_damage_get_bounds(self), lh_draw_damage_get_rects_mut(self));
    lh_draw_damage_set_count(self, 1U);
}

lh_void
lh_draw_damage_add(lh_draw_damage_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(rect);
    if (lh_math_eq(lh_draw_damage_get_capacity(self), 0U) || lh_draw_damage_is_full_frame(self))
    {
        return;
    }

    lh_math_rect_t clipped;
    if (!lh_math_rect_try_get_intersection(rect, lh_draw_damage_get_bounds(self),
                                           lh_addr_of(clipped)))
    {
        return;
    }

    lh_math_rect_t *rects = lh_draw_damage_get_rects_mut(self);
    lh_usize_t count = lh_draw_damage_get_count(self);

    lh_bool_t merged = lh_bool_true;
    while (merged)
    {
        merged = lh_bool_false;
        for (lh_usize_t i = 0U; i < count; ++i)
        {
            if (lh_math_rect_intersects(lh_addr_of(clipped), rects + i))
            {
                lh_math_rect_t combined;
                lh_math_rect_union(lh_addr_of(clipped), rects + i, lh_addr_of(combined));
                clipped = combined;
                rects[i] = rects[count - 1U];
                count -= 1U;
                merged = lh_bool_true;
                break;
            }
        }
    }

    lh_u64_t total_area = lh_cast_static(lh_u64_t, lh_math_rect_get_width(lh_addr_of(clipped))) *
                          lh_cast_static(lh_u64_t, lh_math_rect_get_height(lh_addr_of(clipped)));
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        total_area += lh_cast_static(lh_u64_t, lh_math_rect_get_width(rects + i)) *
                      lh_cast_static(lh_u64_t, lh_math_rect_get_height(rects + i));
    }

    const lh_math_rect_t *bounds = lh_draw_damage_get_bounds(self);
    const lh_u64_t bounds_area = lh_cast_static(lh_u64_t, lh_math_rect_get_width(bounds)) *
                                 lh_cast_static(lh_u64_t, lh_math_rect_get_height(bounds));

    if (lh_math_ge(count, lh_draw_damage_get_capacity(self)) ||
        lh_math_gt(total_area * 2U, bounds_area))
    {
        lh_draw_damage_mark_full(self);
        return;
    }

    rects[count] = clipped;
    lh_draw_damage_set_count(self, count + 1U);
}
