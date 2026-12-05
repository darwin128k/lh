/**
 * @file palette.c
 * @brief Colours a pixel names by index.
 */

#include <lh/core/draw/palette.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_u32_t *
lh_draw_palette_get_colors(const lh_draw_palette_t *self)
{
    lh_assert_runtime_ref(self);
    return self->colors;
}

lh_void
lh_draw_palette_set_colors(lh_draw_palette_t *self, const lh_u32_t *colors)
{
    lh_assert_runtime_ref(self);
    self->colors = colors;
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
lh_draw_palette_init(lh_draw_palette_t *self, const lh_u32_t *colors, lh_usize_t count)
{
    lh_draw_palette_set_colors(self, colors);
    lh_draw_palette_set_count(self, count);
}

lh_u32_t
lh_draw_palette_get_color(const lh_draw_palette_t *self, lh_usize_t index)
{
    return lh_draw_palette_get_colors(self)[index];
}

lh_bool_t
lh_draw_palette_try_find(const lh_draw_palette_t *self, lh_u32_t color, lh_usize_t *out)
{
    lh_assert_runtime_ref(out);
    const lh_usize_t count = lh_draw_palette_get_count(self);
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        if (lh_draw_color_is_same_rgb(lh_draw_palette_get_color(self, i), color))
        {
            *out = i;
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

LH_ATTRIBUTE_NO_INLINE
lh_usize_t
lh_draw_palette_find_nearest(const lh_draw_palette_t *self, lh_u32_t color)
{
    lh_usize_t exact;
    lh_return_if(lh_draw_palette_try_find(self, color, lh_addr_of(exact)), exact);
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

lh_bool_t
lh_draw_palette_try_convert(lh_ptr context, lh_u32_t color, lh_u32_t *out)
{
    lh_return_ifn(lh_draw_color_is_mostly_opaque(color), lh_bool_false);
    const lh_draw_palette_t *self = lh_cast_static(const lh_draw_palette_t *, context);
    lh_usize_t exact;
    if (lh_draw_palette_try_find(self, color, lh_addr_of(exact)))
    {
        *out = lh_cast_static(lh_u32_t, exact);
        return lh_bool_true;
    }
    *out = lh_cast_static(lh_u32_t, lh_draw_palette_find_nearest(self, color));
    return lh_bool_true;
}
