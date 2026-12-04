/**
 * @file fill.c
 * @brief One fill as the machine hands it to a backend.
 */

#include <lh/core/draw/fill.h>

#include <lh/core/assert/runtime.h>

const lh_math_rect_t *
lh_draw_fill_get_rect(const lh_draw_fill_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_math_rect_t *
lh_draw_fill_get_rect_mut(lh_draw_fill_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_u32_t
lh_draw_fill_get_color(const lh_draw_fill_t *self)
{
    lh_assert_runtime_ref(self);
    return self->color;
}

lh_void
lh_draw_fill_set_color(lh_draw_fill_t *self, lh_u32_t color)
{
    lh_assert_runtime_ref(self);
    self->color = color;
}

lh_void
lh_draw_fill_init(lh_draw_fill_t *self, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_assert_runtime_ref(rect);
    *lh_draw_fill_get_rect_mut(self) = *rect;
    lh_draw_fill_set_color(self, color);
}
