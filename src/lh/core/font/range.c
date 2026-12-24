/**
 * @file range.c
 * @brief A contiguous run of code points in a font.
 */

#include <lh/core/font/range.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

lh_u32_t
lh_font_range_get_first(const lh_font_range_t *self)
{
    lh_assert_runtime_ref(self);
    return self->first;
}

lh_void
lh_font_range_set_first(lh_font_range_t *self, lh_u32_t first)
{
    lh_assert_runtime_ref(self);
    self->first = first;
}

lh_u32_t
lh_font_range_get_length(const lh_font_range_t *self)
{
    lh_assert_runtime_ref(self);
    return self->length;
}

lh_void
lh_font_range_set_length(lh_font_range_t *self, lh_u32_t length)
{
    lh_assert_runtime_ref(self);
    self->length = length;
}

lh_u32_t
lh_font_range_get_base(const lh_font_range_t *self)
{
    lh_assert_runtime_ref(self);
    return self->base;
}

lh_void
lh_font_range_set_base(lh_font_range_t *self, lh_u32_t base)
{
    lh_assert_runtime_ref(self);
    self->base = base;
}

lh_void
lh_font_range_init(lh_font_range_t *self, lh_u32_t first, lh_u32_t length, lh_u32_t base)
{
    lh_font_range_set_first(self, first);
    lh_font_range_set_length(self, length);
    lh_font_range_set_base(self, base);
}

lh_bool_t
lh_font_range_contains(const lh_font_range_t *self, lh_u32_t code)
{
    const lh_u32_t first = lh_font_range_get_first(self);
    const lh_u32_t length = lh_font_range_get_length(self);
    return lh_math_ge(code, first) && lh_math_lt(code - first, length);
}

lh_bool_t
lh_font_range_try_get_glyph_index(const lh_font_range_t *self, lh_u32_t code, lh_u32_t *out_index)
{
    lh_assert_runtime_ref(out_index);
    lh_return_ifn(lh_font_range_contains(self, code), lh_bool_false);
    *out_index = lh_font_range_get_base(self) + (code - lh_font_range_get_first(self));
    return lh_bool_true;
}

lh_bool_t
lh_font_ranges_are_valid(const lh_font_range_t *ranges, lh_usize_t count)
{
    if (lh_math_eq(count, 0U))
    {
        return lh_bool_true;
    }
    lh_assert_runtime_ref(ranges);

    lh_u32_t prev_end = 0U;
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        const lh_u32_t first = lh_font_range_get_first(ranges + i);
        const lh_u32_t length = lh_font_range_get_length(ranges + i);
        lh_return_if(lh_math_eq(length, 0U), lh_bool_false);
        lh_return_if(lh_math_gt(length, LH_U32_T_MAX - first), lh_bool_false);
        if (lh_math_gt(i, 0U))
        {
            lh_return_if(lh_math_lt(first, prev_end), lh_bool_false);
        }
        prev_end = first + length;
    }
    return lh_bool_true;
}

lh_bool_t
lh_font_ranges_try_find_glyph_index(const lh_font_range_t *ranges, lh_usize_t count, lh_u32_t code,
                                    lh_u32_t *out_index)
{
    lh_assert_runtime_ref(out_index);
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        if (lh_font_range_try_get_glyph_index(ranges + i, code, out_index))
        {
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}
