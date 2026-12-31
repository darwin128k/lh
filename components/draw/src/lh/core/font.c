/**
 * @file font.c
 * @brief A non-owning bitmap font and glyph mask atlas.
 */

#include <lh/core/font.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/char/map.h>
#include <lh/core/math.h>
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

lh_math_scalar_t
lh_font_get_glyph_advance(const lh_font_t *self, lh_u32_t code)
{
    lh_u16_t glyph_index = 0U;

    if (!lh_font_try_find_glyph(self, code, lh_addr_of(glyph_index)))
    {
        return 0;
    }
    const lh_font_glyph_t *glyphs = lh_font_get_glyphs(self);

    return lh_cast_static(lh_math_scalar_t, lh_font_glyph_get_advance(glyphs + glyph_index));
}

lh_math_scalar_t
lh_font_measure_x(const lh_font_t *self, lh_str_view_t text, lh_usize_t byte_offset)
{
    lh_assert_runtime_ref(self);

    const lh_usize_t length = lh_str_view_get_size(lh_addr_of(text));
    const lh_usize_t limit = lh_math_min(byte_offset, length);
    const lh_char_t *chars = lh_str_view_get_data(lh_addr_of(text));
    lh_math_scalar_t x = 0;
    lh_usize_t offset = 0U;

    while (lh_math_lt(offset, limit))
    {
        lh_u32_t code = 0U;
        lh_u32_t step = 0U;

        if (!lh_str_utf8_try_decode(chars, limit, offset, lh_addr_of(code), lh_addr_of(step)))
        {
            offset += 1U;
            continue;
        }
        offset += step;
        x += lh_font_get_glyph_advance(self, code);
    }
    return x;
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
    lh_math_size_init(out_size, lh_font_measure_x(self, text, length),
                      lh_cast_static(lh_math_scalar_t, lh_font_get_line_height(self)));
}

lh_usize_t
lh_font_hit_test(const lh_font_t *self, lh_str_view_t text, lh_math_scalar_t x)
{
    lh_assert_runtime_ref(self);
    lh_return_if(x <= 0, 0U);

    const lh_usize_t length = lh_str_view_get_size(lh_addr_of(text));
    const lh_char_t *chars = lh_str_view_get_data(lh_addr_of(text));
    lh_math_scalar_t pen_x = 0;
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
        const lh_math_scalar_t advance = lh_font_get_glyph_advance(self, code);

        if (x < pen_x + (advance / 2))
        {
            return offset;
        }
        pen_x += advance;
        offset += step;
    }
    return length;
}

lh_bool_t
lh_font_wrap_next(const lh_font_t *self, lh_str_view_t text, lh_usize_t start_offset,
                  lh_math_scalar_t max_width, lh_usize_t *out_line_end, lh_usize_t *out_next_offset,
                  lh_math_scalar_t *out_width)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(out_line_end);
    lh_assert_runtime_ref(out_next_offset);

    const lh_usize_t length = lh_str_view_get_size(lh_addr_of(text));

    if (!lh_math_lt(start_offset, length))
    {
        *out_line_end = length;
        *out_next_offset = length;
        if (lh_null_ne(out_width))
        {
            *out_width = 0;
        }
        return lh_bool_false;
    }

    const lh_char_t *chars = lh_str_view_get_data(lh_addr_of(text));
    lh_usize_t offset = start_offset;
    lh_usize_t last_break_end = start_offset;
    lh_usize_t last_break_next = start_offset;
    lh_math_scalar_t last_break_width = 0;
    lh_bool_t has_break = lh_bool_false;
    lh_math_scalar_t width = 0;

    while (lh_math_lt(offset, length))
    {
        lh_u32_t code = 0U;
        lh_u32_t step = 0U;

        if (!lh_str_utf8_try_decode(chars, length, offset, lh_addr_of(code), lh_addr_of(step)))
        {
            offset += 1U;
            continue;
        }
        if (code == lh_char_map_lf)
        {
            *out_line_end = offset;
            *out_next_offset = offset + step;
            if (lh_null_ne(out_width))
            {
                *out_width = width;
            }
            return lh_bool_true;
        }
        if (code == lh_char_map_cr)
        {
            lh_usize_t next = offset + step;

            if (lh_math_lt(next, length) && chars[next] == lh_char_map_lf)
            {
                next += 1U;
            }
            *out_line_end = offset;
            *out_next_offset = next;
            if (lh_null_ne(out_width))
            {
                *out_width = width;
            }
            return lh_bool_true;
        }

        const lh_math_scalar_t advance = lh_font_get_glyph_advance(self, code);

        if (code == lh_char_map_space || code == lh_char_map_ht)
        {
            last_break_end = offset;
            last_break_next = offset + step;
            last_break_width = width;
            has_break = lh_bool_true;
        }
        if (lh_math_gt(offset, start_offset) && width + advance > max_width &&
            code != lh_char_map_space && code != lh_char_map_ht)
        {
            if (has_break)
            {
                *out_line_end = last_break_end;
                *out_next_offset = last_break_next;
                if (lh_null_ne(out_width))
                {
                    *out_width = last_break_width;
                }
            }
            else
            {
                *out_line_end = offset;
                *out_next_offset = offset;
                if (lh_null_ne(out_width))
                {
                    *out_width = width;
                }
            }
            return lh_bool_true;
        }
        width += advance;
        offset += step;
    }

    *out_line_end = length;
    *out_next_offset = length;
    if (lh_null_ne(out_width))
    {
        *out_width = width;
    }
    return lh_bool_true;
}
