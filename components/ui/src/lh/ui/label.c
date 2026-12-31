/**
 * @file label.c
 * @brief An OS-free UI text label.
 */

#include <lh/ui/label.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/str/utf8.h>

const lh_math_rect_t *
lh_ui_label_get_rect(const lh_ui_label_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_label_set_rect(lh_ui_label_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

const lh_font_t *
lh_ui_label_get_font(const lh_ui_label_t *self)
{
    lh_assert_runtime_ref(self);
    return self->font;
}

lh_void
lh_ui_label_set_font(lh_ui_label_t *self, const lh_font_t *font)
{
    lh_assert_runtime_ref(self);
    self->font = font;
}

const lh_str_view_t *
lh_ui_label_get_text(const lh_ui_label_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->text);
}

lh_void
lh_ui_label_set_text(lh_ui_label_t *self, lh_str_view_t text)
{
    lh_assert_runtime_ref(self);
    lh_str_view_init_by_other(lh_addr_of(self->text), lh_addr_of(text));
}

lh_u32_t
lh_ui_label_get_color(const lh_ui_label_t *self)
{
    lh_assert_runtime_ref(self);
    return self->color;
}

lh_void
lh_ui_label_set_color(lh_ui_label_t *self, lh_u32_t color)
{
    lh_assert_runtime_ref(self);
    self->color = color;
}

lh_ui_align_t
lh_ui_label_get_h_align(const lh_ui_label_t *self)
{
    lh_assert_runtime_ref(self);
    return self->h_align;
}

lh_ui_align_t
lh_ui_label_get_v_align(const lh_ui_label_t *self)
{
    lh_assert_runtime_ref(self);
    return self->v_align;
}

lh_void
lh_ui_label_set_align(lh_ui_label_t *self, lh_ui_align_t h_align, lh_ui_align_t v_align)
{
    lh_assert_runtime_ref(self);
    self->h_align = h_align;
    self->v_align = v_align;
}

lh_void
lh_ui_label_init(lh_ui_label_t *self, const lh_math_rect_t *rect, const lh_font_t *font,
                 lh_str_view_t text, lh_u32_t color)
{
    lh_assert_runtime_ref(self);
    lh_ui_label_set_rect(self, rect);
    lh_ui_label_set_font(self, font);
    lh_ui_label_set_text(self, text);
    lh_ui_label_set_color(self, color);
    lh_ui_label_set_align(self, lh_ui_align_start, lh_ui_align_start);
}

lh_void
lh_ui_label_paint(const lh_ui_label_t *self, lh_draw_canvas_t *canvas)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(canvas);

    const lh_font_t *font = lh_ui_label_get_font(self);
    if (lh_null_eq(font))
    {
        return;
    }

    const lh_str_view_t *text = lh_ui_label_get_text(self);
    const lh_usize_t length = lh_str_view_get_size(text);
    if (lh_math_eq(length, 0U))
    {
        return;
    }

    const lh_math_rect_t *rect = lh_ui_label_get_rect(self);
    lh_math_scalar_t pen_x = lh_math_rect_get_x(rect);
    const lh_ui_align_t h_align = lh_ui_label_get_h_align(self);
    if (h_align != lh_ui_align_start)
    {
        lh_math_size_t measured;
        lh_font_measure_text(font, *text, lh_addr_of(measured));
        const lh_math_scalar_t spare_w =
            lh_math_rect_get_width(rect) - lh_math_size_get_width(lh_addr_of(measured));
        pen_x += (h_align == lh_ui_align_center) ? (spare_w / 2) : spare_w;
    }

    const lh_s32_t ascent = lh_font_get_ascent(font);
    const lh_ui_align_t v_align = lh_ui_label_get_v_align(self);
    lh_math_scalar_t baseline_y =
        lh_math_rect_get_y(rect) + lh_cast_static(lh_math_scalar_t, ascent);
    if (v_align == lh_ui_align_center)
    {
        const lh_s32_t cap = lh_font_get_cap_height(font);
        const lh_math_scalar_t visual_h =
            lh_cast_static(lh_math_scalar_t, (cap > 0) ? cap : ascent);
        baseline_y = lh_math_rect_get_y(rect) + (lh_math_rect_get_height(rect) + visual_h) / 2;
    }
    else if (v_align == lh_ui_align_end)
    {
        const lh_s32_t descent = lh_math_max(0, lh_font_get_line_height(font) - ascent);
        baseline_y = lh_math_rect_get_y(rect) + lh_math_rect_get_height(rect) -
                     lh_cast_static(lh_math_scalar_t, descent);
    }
    const lh_u32_t color = lh_ui_label_get_color(self);
    const lh_font_glyph_t *glyphs = lh_font_get_glyphs(font);
    const lh_draw_mask_t *masks = lh_font_get_masks(font);
    const lh_char_t *chars = lh_str_view_get_data(text);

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
        if (!lh_font_try_find_glyph(font, code, lh_addr_of(glyph_index)))
        {
            continue;
        }

        const lh_font_glyph_t *glyph = glyphs + glyph_index;
        const lh_draw_mask_t *mask = masks + glyph_index;
        const lh_u32_t width = lh_draw_mask_get_width(mask);
        const lh_u32_t height = lh_draw_mask_get_height(mask);
        if (lh_math_gt(width, 0U) && lh_math_gt(height, 0U))
        {
            lh_math_rect_t dst;
            lh_math_rect_init(
                lh_addr_of(dst),
                pen_x + lh_cast_static(lh_math_scalar_t, lh_font_glyph_get_left(glyph)),
                baseline_y + lh_cast_static(lh_math_scalar_t, lh_font_glyph_get_top(glyph)),
                lh_cast_static(lh_math_scalar_t, width), lh_cast_static(lh_math_scalar_t, height));
            lh_draw_canvas_blit_mask(canvas, lh_addr_of(dst), color, glyph_index);
        }

        pen_x += lh_cast_static(lh_math_scalar_t, lh_font_glyph_get_advance(glyph));
    }
}

const lh_math_rect_t *
lh_ui_label_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_label_get_rect(lh_cast_static(const lh_ui_label_t *, instance));
}

lh_void
lh_ui_label_widget_measure(const lh_ptr instance, const lh_math_size_t *available,
                           lh_math_size_t *out_desired)
{
    (void)available;
    const lh_ui_label_t *self = lh_cast_static(const lh_ui_label_t *, instance);
    const lh_font_t *font = lh_ui_label_get_font(self);
    if (lh_null_ne(font))
    {
        lh_font_measure_text(font, *lh_ui_label_get_text(self), out_desired);
        return;
    }
    const lh_math_rect_t *rect = lh_ui_label_get_rect(self);
    lh_math_size_init(out_desired, lh_math_rect_get_width(rect), lh_math_rect_get_height(rect));
}

lh_void
lh_ui_label_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_label_set_rect(lh_cast_static(lh_ui_label_t *, instance), rect);
}

lh_void
lh_ui_label_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_label_paint(lh_cast_static(const lh_ui_label_t *, instance), canvas);
}

static const lh_ui_widget_api_t lh_ui_label_widget_api = {lh_ui_label_widget_get_rect,
                                                          lh_ui_label_widget_measure,
                                                          lh_ui_label_widget_arrange,
                                                          lh_ui_label_widget_paint,
                                                          lh_null,
                                                          lh_null};

const lh_ui_widget_api_t *
lh_ui_label_get_widget_api(void)
{
    return lh_addr_of(lh_ui_label_widget_api);
}
