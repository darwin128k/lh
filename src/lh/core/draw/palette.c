/**
 * @file palette.c
 * @brief Up to 16 colours a 4-bit pixel names by index.
 */

#include <lh/core/draw/palette.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

lh_u32_t
lh_draw_palette_get_color(const lh_draw_palette_t *self, lh_usize_t index)
{
    lh_assert_runtime_ref(self);
    return self->colors[index];
}

lh_void
lh_draw_palette_set_color(lh_draw_palette_t *self, lh_usize_t index, lh_u32_t color)
{
    lh_assert_runtime_ref(self);
    self->colors[index] = color;
}

lh_usize_t
lh_draw_palette_get_count(const lh_draw_palette_t *self)
{
    lh_assert_runtime_ref(self);
    return self->count;
}

lh_void
lh_draw_palette_set_count(lh_draw_palette_t *self, lh_usize_t count)
{
    lh_assert_runtime_ref(self);
    self->count = count;
}

lh_void
lh_draw_palette_init(lh_draw_palette_t *self)
{
    lh_draw_palette_set_count(self, 0U);
}

lh_bool_t
lh_draw_palette_try_add(lh_draw_palette_t *self, lh_u32_t color)
{
    const lh_usize_t count = lh_draw_palette_get_count(self);
    lh_return_ifn(lh_math_lt(count, LH_DRAW_PALETTE_SIZE), lh_bool_false);
    lh_draw_palette_set_color(self, count, color);
    lh_draw_palette_set_count(self, count + 1U);
    return lh_bool_true;
}

lh_usize_t
lh_draw_palette_find_nearest(const lh_draw_palette_t *self, lh_u32_t color)
{
    const lh_usize_t count = lh_draw_palette_get_count(self);
    lh_assert_runtime_ifn(lh_math_ne(count, 0U), lh_runtime_error_code_out_of_range);
    lh_usize_t best = 0U;
    lh_u32_t best_distance = lh_draw_color_get_distance(lh_draw_palette_get_color(self, 0U), color);
    for (lh_usize_t i = 1U; i < count; ++i)
    {
        const lh_u32_t distance =
            lh_draw_color_get_distance(lh_draw_palette_get_color(self, i), color);
        if (lh_math_lt(distance, best_distance))
        {
            best = i;
            best_distance = distance;
        }
    }
    return best;
}

lh_void
lh_draw_palette_add(lh_draw_palette_t *self, lh_u32_t color)
{
    lh_runtime_check_ifn(lh_draw_palette_try_add(self, color), lh_runtime_error_code_not_accepted);
}
