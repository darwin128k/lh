/** @file damage.c @brief Bounded pixel-space dirty rectangle journal. */

#include <lh/ui/damage.h>

#include <lh/core/null.h>
#include <lh/core/util/addr.h>

lh_u8_t
lh_ui_damage_get_size(const lh_ui_damage_t *self)
{
    return self->size;
}

void
lh_ui_damage_set_size(lh_ui_damage_t *self, lh_u8_t size)
{
    self->size = size;
}

const lh_math_rect_t *
lh_ui_damage_get_bounds(const lh_ui_damage_t *self)
{
    return &self->bounds;
}

const lh_math_rect_t *
lh_ui_damage_get_rectangles(const lh_ui_damage_t *self)
{
    return self->rectangles;
}

lh_math_rect_t *
lh_ui_damage_get_rectangles_mut(lh_ui_damage_t *self)
{
    return self->rectangles;
}

void
lh_ui_damage_set_rectangles(lh_ui_damage_t *self, lh_math_rect_t *rectangles)
{
    self->rectangles = rectangles;
}

lh_u8_t
lh_ui_damage_get_capacity(const lh_ui_damage_t *self)
{
    return self->capacity;
}

void
lh_ui_damage_set_capacity(lh_ui_damage_t *self, lh_u8_t capacity)
{
    self->capacity = capacity;
}

lh_bool_t
lh_ui_damage_touches(const lh_math_rect_t *a, const lh_math_rect_t *b)
{
    if (lh_math_rect_is_empty(a) || lh_math_rect_is_empty(b))
    {
        return lh_bool_false;
    }
    lh_s32_t ax = lh_math_rect_get_x(a), ay = lh_math_rect_get_y(a);
    lh_s32_t bx = lh_math_rect_get_x(b), by = lh_math_rect_get_y(b);
    lh_s32_t ar = ax + lh_math_rect_get_width(a), ab = ay + lh_math_rect_get_height(a);
    lh_s32_t br = bx + lh_math_rect_get_width(b), bb = by + lh_math_rect_get_height(b);
    return (lh_bool_t)(ax <= br && bx <= ar && ay <= bb && by <= ab);
}

lh_math_rect_t *
lh_ui_damage_get_bounds_mut(lh_ui_damage_t *self)
{
    return lh_addr_of(self->bounds);
}

void
lh_ui_damage_set_bounds(lh_ui_damage_t *self, const lh_math_rect_t *bounds)
{
    lh_math_rect_init(lh_ui_damage_get_bounds_mut(self), lh_math_rect_get_x(bounds),
                   lh_math_rect_get_y(bounds), lh_math_rect_get_width(bounds),
                   lh_math_rect_get_height(bounds));
}

const lh_math_rect_t *
lh_ui_damage_get_rectangle(const lh_ui_damage_t *self, lh_u8_t index)
{
    return index < lh_ui_damage_get_size(self) ? lh_ui_damage_get_rectangles(self) + index
                                               : lh_null;
}

lh_math_rect_t *
lh_ui_damage_get_storage_rectangle_mut(lh_ui_damage_t *self, lh_u8_t index)
{
    return index < lh_ui_damage_get_capacity(self) &&
                   lh_ui_damage_get_rectangles_mut(self) != lh_null
               ? lh_ui_damage_get_rectangles_mut(self) + index
               : lh_null;
}

lh_bool_t
lh_ui_damage_is_empty(const lh_ui_damage_t *self)
{
    return (lh_bool_t)(lh_ui_damage_get_size(self) == 0);
}

void
lh_ui_damage_clear(lh_ui_damage_t *self)
{
    lh_ui_damage_set_size(self, 0);
}

void
lh_ui_damage_clear_rectangle(lh_ui_damage_t *self, lh_u8_t index)
{
    lh_u8_t size = lh_ui_damage_get_size(self);
    lh_math_rect_t *rectangles = lh_ui_damage_get_rectangles_mut(self);

    if (index >= size)
    {
        return;
    }

    --size;
    rectangles[index] = rectangles[size];
    lh_ui_damage_set_size(self, size);
}

void
lh_ui_damage_mark(lh_ui_damage_t *self, const lh_math_rect_t *rectangle)
{
    lh_math_rect_t merged;
    lh_math_rect_t *rectangles = lh_ui_damage_get_rectangles_mut(self);
    const lh_math_rect_t *bounds = lh_ui_damage_get_bounds(self);
    lh_u8_t size = lh_ui_damage_get_size(self);
    lh_u8_t capacity = lh_ui_damage_get_capacity(self);
    lh_u8_t index = 0;

    if (capacity == 0 || lh_math_rect_is_empty(rectangle) ||
        !lh_math_rect_try_get_intersection(rectangle, bounds, &merged))
    {
        return;
    }

    while (index < size)
    {
        if (lh_ui_damage_touches(&merged, &rectangles[index]))
        {
            lh_math_rect_union(&merged, &rectangles[index], &merged);
            --size;
            rectangles[index] = rectangles[size];
            index = 0;
        }
        else
        {
            ++index;
        }
    }

    if (size == capacity)
    {
        for (index = 0; index < size; ++index)
        {
            lh_math_rect_union(&merged, &rectangles[index], &merged);
        }
        size = 1;
        rectangles[0] = merged;
    }
    else
    {
        rectangles[size] = merged;
        ++size;
    }

    lh_ui_damage_set_size(self, size);
}

void
lh_ui_damage_init(lh_ui_damage_t *self, lh_math_rect_t *rectangles, lh_u8_t capacity,
                  const lh_math_rect_t *bounds)
{
    lh_ui_damage_set_rectangles(self, rectangles);
    lh_ui_damage_set_capacity(self, capacity);
    lh_ui_damage_set_bounds(self, bounds);
    lh_ui_damage_set_size(self, 0);
}
