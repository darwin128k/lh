/**
 * @file font.c
 * @brief A non-owning bitmap font and glyph mask atlas.
 */

#include <lh/core/font.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/str/utf8.h>
#include <lh/core/util/return.h>

const lh_font_range_t *
lh_font_get_ranges(const lh_font_t *self)
{
    lh_assert_runtime_ref(self);
    return self->ranges;
}

lh_void
lh_font_set_ranges(lh_font_t *self, const lh_font_range_t *ranges)
{
    lh_assert_runtime_ref(self);
    self->ranges = ranges;
}

lh_usize_t
lh_font_get_range_count(const lh_font_t *self)
{
    lh_assert_runtime_ref(self);
    return self->range_count;
}

lh_void
lh_font_set_range_count(lh_font_t *self, lh_usize_t range_count)
{
    lh_assert_runtime_ref(self);
    self->range_count = range_count;
}

const lh_font_glyph_t *
lh_font_get_glyphs(const lh_font_t *self)
{
    lh_assert_runtime_ref(self);
    return self->glyphs;
}

lh_void
lh_font_set_glyphs(lh_font_t *self, const lh_font_glyph_t *glyphs)
{
    lh_assert_runtime_ref(self);
    self->glyphs = glyphs;
}

const lh_draw_mask_t *
lh_font_get_masks(const lh_font_t *self)
{
    lh_assert_runtime_ref(self);
    return self->masks;
}

lh_void
lh_font_set_masks(lh_font_t *self, const lh_draw_mask_t *masks)
{
    lh_assert_runtime_ref(self);
    self->masks = masks;
}

lh_usize_t
lh_font_get_glyph_count(const lh_font_t *self)
{
    lh_assert_runtime_ref(self);
    return self->glyph_count;
}

lh_void
lh_font_set_glyph_count(lh_font_t *self, lh_usize_t glyph_count)
{
    lh_assert_runtime_ref(self);
    self->glyph_count = glyph_count;
}

lh_s32_t
lh_font_get_ascent(const lh_font_t *self)
{
    lh_assert_runtime_ref(self);
    return self->ascent;
}

lh_void
lh_font_set_ascent(lh_font_t *self, lh_s32_t ascent)
{
    lh_assert_runtime_ref(self);
    self->ascent = ascent;
}

lh_s32_t
lh_font_get_line_height(const lh_font_t *self)
{
    lh_assert_runtime_ref(self);
    return self->line_height;
}

lh_void
lh_font_set_line_height(lh_font_t *self, lh_s32_t line_height)
{
    lh_assert_runtime_ref(self);
    self->line_height = line_height;
}

lh_s32_t
lh_font_get_cap_height(const lh_font_t *self)
{
    lh_assert_runtime_ref(self);
    return self->cap_height;
}

lh_void
lh_font_set_cap_height(lh_font_t *self, lh_s32_t cap_height)
{
    lh_assert_runtime_ref(self);
    self->cap_height = cap_height;
}

lh_void
lh_font_init(lh_font_t *self, const lh_font_range_t *ranges, lh_usize_t range_count,
             const lh_font_glyph_t *glyphs, const lh_draw_mask_t *masks, lh_usize_t glyph_count,
             lh_s32_t ascent, lh_s32_t line_height, lh_s32_t cap_height)
{
    lh_font_set_ranges(self, ranges);
    lh_font_set_range_count(self, range_count);
    lh_font_set_glyphs(self, glyphs);
    lh_font_set_masks(self, masks);
    lh_font_set_glyph_count(self, glyph_count);
    lh_font_set_ascent(self, ascent);
    lh_font_set_line_height(self, line_height);
    lh_font_set_cap_height(self, cap_height);
}

lh_bool_t
lh_font_try_find_glyph(const lh_font_t *self, lh_u32_t code, lh_u16_t *out_index)
{
    lh_assert_runtime_ref(out_index);
    lh_u32_t index = 0U;
    lh_return_ifn(lh_font_ranges_try_find_glyph_index(lh_font_get_ranges(self),
                                                      lh_font_get_range_count(self), code,
                                                      lh_addr_of(index)),
                  lh_bool_false);
    lh_return_ifn(lh_math_lt(lh_cast_static(lh_usize_t, index), lh_font_get_glyph_count(self)),
                  lh_bool_false);
    lh_return_ifn(lh_math_le(index, LH_U16_T_MAX), lh_bool_false);
    *out_index = lh_cast_static(lh_u16_t, index);
    return lh_bool_true;
}

lh_void
lh_font_measure_text(const lh_font_t *self, lh_str_view_t text, lh_math_size_t *out_size)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(out_size);

    const lh_usize_t length = lh_str_view_get_size(lh_addr_of(text));
    if (lh_math_eq(length, 0U))
    {
        lh_math_size_init_empty(out_size);
        return;
    }

    const lh_char_t *chars = lh_str_view_get_data(lh_addr_of(text));
    const lh_font_glyph_t *glyphs = lh_font_get_glyphs(self);
    lh_math_scalar_t width = 0;
    lh_usize_t offset = 0U;
    while (lh_math_lt(offset, length))
    {
        lh_u32_t code = 0U;
        lh_u32_t step = 0U;
        if (!lh_str_utf8_try_decode(chars, length, offset, lh_addr_of(code), lh_addr_of(step)))
        {
            offset += 1U;
            continue;
        }
        offset += step;

        lh_u16_t glyph_index = 0U;
        if (lh_font_try_find_glyph(self, code, lh_addr_of(glyph_index)))
        {
            width +=
                lh_cast_static(lh_math_scalar_t, lh_font_glyph_get_advance(glyphs + glyph_index));
        }
    }

    lh_math_size_init(out_size, width,
                      lh_cast_static(lh_math_scalar_t, lh_font_get_line_height(self)));
}
