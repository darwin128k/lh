/**
 * @file glyph.c
 * @brief Placement and advance metrics of one glyph.
 */

#include <lh/core/font/glyph.h>

#include <lh/core/assert/runtime.h>

lh_s16_t
lh_font_glyph_get_left(const lh_font_glyph_t *self)
{
    lh_assert_runtime_ref(self);
    return self->left;
}

lh_void
lh_font_glyph_set_left(lh_font_glyph_t *self, lh_s16_t left)
{
    lh_assert_runtime_ref(self);
    self->left = left;
}

lh_s16_t
lh_font_glyph_get_top(const lh_font_glyph_t *self)
{
    lh_assert_runtime_ref(self);
    return self->top;
}

lh_void
lh_font_glyph_set_top(lh_font_glyph_t *self, lh_s16_t top)
{
    lh_assert_runtime_ref(self);
    self->top = top;
}

lh_u16_t
lh_font_glyph_get_advance(const lh_font_glyph_t *self)
{
    lh_assert_runtime_ref(self);
    return self->advance;
}

lh_void
lh_font_glyph_set_advance(lh_font_glyph_t *self, lh_u16_t advance)
{
    lh_assert_runtime_ref(self);
    self->advance = advance;
}

lh_void
lh_font_glyph_init(lh_font_glyph_t *self, lh_s16_t left, lh_s16_t top, lh_u16_t advance)
{
    lh_font_glyph_set_left(self, left);
    lh_font_glyph_set_top(self, top);
    lh_font_glyph_set_advance(self, advance);
}
