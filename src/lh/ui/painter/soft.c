/**
 * @file soft.c
 * @brief The software painter of `lh/ui`: the painter contract over a buffer of
 *        `0xAARRGGBB` words.
 */

#include <lh/ui/painter/soft.h>

#include <lh/core/char/map.h>
#include <lh/core/pixel/argb.h>
#include <lh/core/pixel/span.h>
#include <lh/core/str/utf8.h>

/* Coverage of a glyph row is read into this many bytes at a time. */
#define LH_UI_PAINTER_SOFT_COVER_RUN 64

const lh_ui_painter_ops_t lh_ui_painter_soft_ops = {
    lh_ui_painter_soft_on_set_clip,         lh_ui_painter_soft_on_fill_rect,
    lh_ui_painter_soft_on_draw_text,        lh_ui_painter_soft_on_measure_text,
    lh_ui_painter_soft_on_draw_image,       lh_ui_painter_soft_on_set_opacity,
    lh_ui_painter_soft_on_get_image_size,   lh_ui_painter_soft_on_get_font_metrics,
    lh_ui_painter_soft_on_get_glyph_metrics};

lh_u32_t *
lh_ui_painter_soft_get_pixels(const lh_ui_painter_soft_t *self)
{
    return self->pixels;
}

lh_void
lh_ui_painter_soft_set_pixels(lh_ui_painter_soft_t *self, lh_u32_t *pixels)
{
    self->pixels = pixels;
}

lh_u16_t
lh_ui_painter_soft_get_width(const lh_ui_painter_soft_t *self)
{
    return self->width;
}

lh_void
lh_ui_painter_soft_set_width(lh_ui_painter_soft_t *self, lh_u16_t width)
{
    self->width = width;
}

lh_u16_t
lh_ui_painter_soft_get_height(const lh_ui_painter_soft_t *self)
{
    return self->height;
}

lh_void
lh_ui_painter_soft_set_height(lh_ui_painter_soft_t *self, lh_u16_t height)
{
    self->height = height;
}

lh_u16_t
lh_ui_painter_soft_get_stride(const lh_ui_painter_soft_t *self)
{
    return self->stride;
}

lh_void
lh_ui_painter_soft_set_stride(lh_ui_painter_soft_t *self, lh_u16_t stride)
{
    self->stride = stride;
}

const lh_math_rect_t *
lh_ui_painter_soft_get_clip(const lh_ui_painter_soft_t *self)
{
    return lh_addr_of(self->clip);
}

lh_void
lh_ui_painter_soft_set_clip(lh_ui_painter_soft_t *self, const lh_math_rect_t *clip)
{
    self->clip = lh_ptr_deref(clip);
}

lh_u8_t
lh_ui_painter_soft_get_opacity(const lh_ui_painter_soft_t *self)
{
    return self->opacity;
}

lh_void
lh_ui_painter_soft_set_opacity(lh_ui_painter_soft_t *self, lh_u8_t opacity)
{
    self->opacity = opacity;
}

const lh_font_t *const *
lh_ui_painter_soft_get_fonts(const lh_ui_painter_soft_t *self)
{
    return self->fonts;
}

lh_void
lh_ui_painter_soft_set_font_list(lh_ui_painter_soft_t *self, const lh_font_t *const *fonts)
{
    self->fonts = fonts;
}

lh_u16_t
lh_ui_painter_soft_get_font_count(const lh_ui_painter_soft_t *self)
{
    return self->font_count;
}

lh_void
lh_ui_painter_soft_set_font_count(lh_ui_painter_soft_t *self, lh_u16_t font_count)
{
    self->font_count = font_count;
}

const lh_ui_image_t *
lh_ui_painter_soft_get_images(const lh_ui_painter_soft_t *self)
{
    return self->images;
}

lh_void
lh_ui_painter_soft_set_image_list(lh_ui_painter_soft_t *self, const lh_ui_image_t *images)
{
    self->images = images;
}

lh_u16_t
lh_ui_painter_soft_get_image_count(const lh_ui_painter_soft_t *self)
{
    return self->image_count;
}

lh_void
lh_ui_painter_soft_set_image_count(lh_ui_painter_soft_t *self, lh_u16_t image_count)
{
    self->image_count = image_count;
}

lh_void
lh_ui_painter_soft_bind(lh_ui_painter_soft_t *self, lh_ui_painter_t *painter)
{
    lh_ui_painter_init(painter, lh_addr_of(lh_ui_painter_soft_ops), self);
}

lh_s32_t
lh_ui_painter_soft_get_run_width(const lh_font_t *font, const char *utf8, lh_u16_t length)
{
    lh_s32_t width = 0;
    lh_usize_t offset = 0U;

    while (offset < length)
    {
        lh_u32_t code;
        lh_u32_t size;
        lh_u32_t index;

        if (!lh_str_utf8_try_decode(utf8, length, offset, lh_addr_of(code), lh_addr_of(size)))
        {
            ++offset;
            continue;
        }
        offset += size;
        if (lh_font_find_index(font, code, lh_addr_of(index)))
        {
            width += lh_cast_static(lh_s32_t, lh_font_get_advance_at(font, index));
        }
    }
    return width;
}

lh_void
lh_ui_painter_soft_set_fonts(lh_ui_painter_soft_t *self, const lh_font_t *const *fonts,
                             lh_u16_t count)
{
    lh_ui_painter_soft_set_font_list(self, fonts);
    lh_ui_painter_soft_set_font_count(self, count);
}

lh_void
lh_ui_painter_soft_set_images(lh_ui_painter_soft_t *self, const lh_ui_image_t *images,
                              lh_u16_t count)
{
    lh_ui_painter_soft_set_image_list(self, images);
    lh_ui_painter_soft_set_image_count(self, count);
}

lh_void
lh_ui_painter_soft_get_target(const lh_ui_painter_soft_t *self, lh_math_rect_t *out)
{
    lh_math_rect_init(out, 0, 0, lh_ui_painter_soft_get_width(self),
                   lh_ui_painter_soft_get_height(self));
}

const lh_font_t *
lh_ui_painter_soft_get_font(const lh_ui_painter_soft_t *self, lh_u16_t font)
{
    if (font >= lh_ui_painter_soft_get_font_count(self) ||
        lh_null_eq(lh_ui_painter_soft_get_fonts(self)))
    {
        return lh_null;
    }
    return lh_ui_painter_soft_get_fonts(self)[font];
}

const lh_ui_image_t *
lh_ui_painter_soft_get_image(const lh_ui_painter_soft_t *self, lh_u16_t image)
{
    if (image >= lh_ui_painter_soft_get_image_count(self) ||
        lh_null_eq(lh_ui_painter_soft_get_images(self)))
    {
        return lh_null;
    }
    return lh_addr_of(lh_ui_painter_soft_get_images(self)[image]);
}

lh_u32_t *
lh_ui_painter_soft_get_row_mut(const lh_ui_painter_soft_t *self, lh_s32_t y)
{
    const lh_usize_t first = lh_cast_static(lh_usize_t, y) *
                             lh_cast_static(lh_usize_t, lh_ui_painter_soft_get_stride(self));

    return lh_addr_of(lh_ui_painter_soft_get_pixels(self)[first]);
}

lh_u32_t
lh_ui_painter_soft_scale_alpha(const lh_ui_painter_soft_t *self, lh_u32_t alpha)
{
    return lh_pixel_channel_div255_round(alpha * lh_ui_painter_soft_get_opacity(self));
}

lh_void
lh_ui_painter_soft_on_set_opacity(lh_void_ptr context, lh_u8_t opacity)
{
    lh_ui_painter_soft_set_opacity(lh_ptr_cast(lh_ui_painter_soft_t, context), opacity);
}

lh_bool_t
lh_ui_painter_soft_on_measure_text(lh_void_ptr context, const char *utf8, lh_u16_t length,
                                   lh_u16_t font, lh_u16_t *width, lh_u16_t *height)
{
    lh_ui_painter_t painter;

    lh_ui_painter_soft_bind(lh_ptr_cast(lh_ui_painter_soft_t, context), lh_addr_of(painter));
    return lh_ui_painter_try_measure_text_from_glyphs(lh_addr_of(painter), utf8, length, font,
                                                      width, height);
}

lh_void
lh_ui_painter_soft_init(lh_ui_painter_soft_t *self, lh_u32_t *pixels, lh_u16_t width,
                        lh_u16_t height, lh_u16_t stride)
{
    lh_math_rect_t target;

    lh_ui_painter_soft_set_pixels(self, pixels);
    lh_ui_painter_soft_set_width(self, width);
    lh_ui_painter_soft_set_height(self, height);
    lh_ui_painter_soft_set_stride(self, stride);
    lh_ui_painter_soft_get_target(self, lh_addr_of(target));
    lh_ui_painter_soft_set_clip(self, lh_addr_of(target));
    lh_ui_painter_soft_set_opacity(self, 255U);
    lh_ui_painter_soft_set_fonts(self, lh_null, 0U);
    lh_ui_painter_soft_set_images(self, lh_null, 0U);
}

lh_void
lh_ui_painter_soft_fill_area(lh_ui_painter_soft_t *self, const lh_math_rect_t *area, lh_u32_t rgb,
                             lh_u32_t alpha)
{
    const lh_s32_t x = lh_math_rect_get_x(area);
    const lh_s32_t top = lh_math_rect_get_y(area);
    const lh_s32_t bottom = top + lh_math_rect_get_height(area);

    for (lh_s32_t y = top; y < bottom; ++y)
    {
        lh_pixel_span_blend_argb(lh_addr_of(lh_ui_painter_soft_get_row_mut(self, y)[x]),
                                 lh_math_rect_get_width(area), rgb, alpha);
    }
}

lh_void
lh_ui_painter_soft_draw_mask(lh_ui_painter_soft_t *self, const lh_pixel_mask_t *mask, lh_s32_t x,
                             lh_s32_t y, const lh_math_rect_t *area, lh_u32_t rgb, lh_u32_t alpha)
{
    const lh_s32_t area_left = lh_math_rect_get_x(area);
    const lh_s32_t area_top = lh_math_rect_get_y(area);
    const lh_s32_t area_right = area_left + lh_math_rect_get_width(area);
    const lh_s32_t area_bottom = area_top + lh_math_rect_get_height(area);
    const lh_s32_t left = lh_math_max(x, area_left);
    const lh_s32_t right = lh_math_min(x + lh_pixel_mask_get_width(mask), area_right);
    const lh_s32_t top = lh_math_max(y, area_top);
    const lh_s32_t bottom = lh_math_min(y + lh_pixel_mask_get_height(mask), area_bottom);
    lh_byte_t cover[LH_UI_PAINTER_SOFT_COVER_RUN];

    /* At 8 bits a pixel the mask already is its coverage -- the commonest glyph: the
       whole visible block goes over in one call, the kernel set up once for it, not
       once a row, whatever the colour's alpha. */
    if (lh_pixel_mask_get_bpp(mask) == 8U)
    {
        if (left < right && top < bottom)
        {
            lh_pixel_span_cover_rect_argb(
                lh_addr_of(lh_ui_painter_soft_get_row_mut(self, top)[left]),
                lh_ui_painter_soft_get_stride(self),
                lh_addr_of(lh_pixel_mask_get_row(mask, top - y)[left - x]),
                lh_pixel_mask_get_row_bytes(mask), lh_cast_static(lh_usize_t, right - left),
                lh_cast_static(lh_usize_t, bottom - top), rgb, alpha);
        }
        return;
    }
    for (lh_s32_t row = top; row < bottom; ++row)
    {
        lh_u32_t *pixels = lh_ui_painter_soft_get_row_mut(self, row);

        for (lh_s32_t at = left; at < right; at += LH_UI_PAINTER_SOFT_COVER_RUN)
        {
            const lh_s32_t count = lh_math_min(right - at, LH_UI_PAINTER_SOFT_COVER_RUN);

            lh_pixel_mask_get_row_coverage(mask, row - y, at - x, count, cover);
            lh_pixel_span_cover_argb(lh_addr_of(pixels[at]), cover,
                                     lh_cast_static(lh_usize_t, count), rgb, alpha);
        }
    }
}

lh_void
lh_ui_painter_soft_on_set_clip(lh_void_ptr context, const lh_math_rect_t *clip)
{
    lh_ui_painter_soft_t *self = lh_ptr_cast(lh_ui_painter_soft_t, context);
    lh_math_rect_t target;

    lh_ui_painter_soft_get_target(self, lh_addr_of(target));
    if (lh_null_eq(clip))
    {
        lh_ui_painter_soft_set_clip(self, lh_addr_of(target));
        return;
    }
    lh_math_rect_t area;

    if (!lh_math_rect_try_get_intersection(clip, lh_addr_of(target), lh_addr_of(area)))
    {
        lh_math_rect_init(lh_addr_of(area), 0, 0, 0U, 0U);
    }
    lh_ui_painter_soft_set_clip(self, lh_addr_of(area));
}

lh_void
lh_ui_painter_soft_sample_row(const lh_ui_painter_soft_t *self, const lh_u32_t *source,
                              lh_u32_t first, lh_u32_t step, lh_u16_t count, lh_u32_t *out)
{
    lh_u32_t source_x = first;

    if (lh_ui_painter_soft_get_opacity(self) == 255U)
    {
        for (lh_u16_t i = 0U; i < count; ++i, source_x += step)
        {
            out[i] = lh_pixel_argb_from_rgba(source[lh_bit_shr(source_x, 16)]);
        }
        return;
    }
    for (lh_u16_t i = 0U; i < count; ++i, source_x += step)
    {
        const lh_u32_t rgba = source[lh_bit_shr(source_x, 16)];
        const lh_u32_t alpha = lh_ui_painter_soft_scale_alpha(self, lh_bit_and(rgba, 0xFFU));

        out[i] = lh_bit_or(lh_bit_and(lh_pixel_argb_from_rgba(rgba), 0x00FFFFFFU),
                           lh_bit_shl(alpha, 24));
    }
}

lh_bool_t
lh_ui_painter_soft_on_get_image_size(lh_void_ptr context, lh_u16_t image, lh_u16_t *width,
                                     lh_u16_t *height)
{
    const lh_ui_image_t *picture =
        lh_ui_painter_soft_get_image(lh_ptr_cast(lh_ui_painter_soft_t, context), image);

    if (lh_null_eq(picture) || lh_null_eq(width) || lh_null_eq(height) ||
        lh_ui_image_get_width(picture) == 0U || lh_ui_image_get_height(picture) == 0U)
    {
        return lh_bool_false;
    }
    lh_ptr_deref(width) = lh_ui_image_get_width(picture);
    lh_ptr_deref(height) = lh_ui_image_get_height(picture);
    return lh_bool_true;
}

lh_bool_t
lh_ui_painter_soft_on_get_font_metrics(lh_void_ptr context, lh_u16_t font, lh_u16_t *ascent,
                                       lh_u16_t *descent, lh_u16_t *line_gap)
{
    const lh_font_t *face =
        lh_ui_painter_soft_get_font(lh_ptr_cast(lh_ui_painter_soft_t, context), font);

    if (lh_null_eq(face) || lh_null_eq(ascent) || lh_null_eq(descent) || lh_null_eq(line_gap))
    {
        return lh_bool_false;
    }
    const lh_s32_t above = lh_math_max(lh_font_get_ascent(face), 0);

    lh_ptr_deref(ascent) = lh_cast_static(lh_u16_t, above);
    lh_ptr_deref(descent) =
        lh_cast_static(lh_u16_t, lh_math_max(lh_font_get_line_height(face) - above, 0));
    lh_ptr_deref(line_gap) = 0U;
    return lh_bool_true;
}

lh_bool_t
lh_ui_painter_soft_on_get_glyph_metrics(lh_void_ptr context, lh_u16_t font, lh_u32_t codepoint,
                                        lh_u16_t *advance, lh_s16_t *bearing_x, lh_s16_t *bearing_y,
                                        lh_u16_t *width, lh_u16_t *height)
{
    const lh_font_t *face =
        lh_ui_painter_soft_get_font(lh_ptr_cast(lh_ui_painter_soft_t, context), font);
    lh_u32_t index;

    if (lh_null_eq(face) || lh_null_eq(advance) || lh_null_eq(bearing_x) || lh_null_eq(bearing_y) ||
        lh_null_eq(width) || lh_null_eq(height))
    {
        return lh_bool_false;
    }
    lh_ptr_deref(bearing_x) = 0;
    if (!lh_font_find_index(face, codepoint, lh_addr_of(index)))
    {
        lh_ptr_deref(advance) = 0U;
        lh_ptr_deref(bearing_y) = 0;
        lh_ptr_deref(width) = 0U;
        lh_ptr_deref(height) = 0U;
        return lh_bool_true;
    }
    const lh_pixel_mask_t *mask = lh_font_get_glyph_at(face, index);

    lh_ptr_deref(advance) = lh_cast_static(lh_u16_t, lh_font_get_advance_at(face, index));
    lh_ptr_deref(bearing_y) = lh_cast_static(lh_s16_t, -lh_font_get_top_at(face, index));
    lh_ptr_deref(width) = lh_cast_static(lh_u16_t, lh_pixel_mask_get_width(mask));
    lh_ptr_deref(height) = lh_cast_static(lh_u16_t, lh_pixel_mask_get_height(mask));
    return lh_bool_true;
}

lh_void
lh_ui_painter_soft_on_draw_image(lh_void_ptr context, const lh_math_rect_t *bounds, lh_u16_t image)
{
    lh_ui_painter_soft_t *self = lh_ptr_cast(lh_ui_painter_soft_t, context);
    const lh_ui_image_t *picture = lh_ui_painter_soft_get_image(self, image);
    lh_math_rect_t area;

    if (lh_null_eq(picture) || lh_null_eq(lh_ui_image_get_pixels(picture)) ||
        lh_ui_image_get_width(picture) == 0U || lh_ui_image_get_height(picture) == 0U ||
        lh_math_rect_is_empty(bounds) ||
        !lh_math_rect_try_get_intersection(bounds, lh_ui_painter_soft_get_clip(self), lh_addr_of(area)))
    {
        return;
    }
    const lh_u32_t source_width = lh_ui_image_get_width(picture);
    const lh_u32_t source_height = lh_ui_image_get_height(picture);
    const lh_u32_t box_width = lh_math_rect_get_width(bounds);
    const lh_u32_t box_height = lh_math_rect_get_height(bounds);
    const lh_s32_t left = lh_math_rect_get_x(&area);
    const lh_s32_t right = left + lh_math_rect_get_width(&area);
    const lh_s32_t top = lh_math_rect_get_y(&area);
    const lh_s32_t bottom = top + lh_math_rect_get_height(&area);

    /* Nearest pixel without a division per pixel: the source column advances by
       source_width / box_width in 16.16 fixed point, from where the clip starts. */
    const lh_u32_t step = (source_width << 16) / box_width;
    const lh_u32_t first = lh_cast_static(lh_u32_t, left - lh_math_rect_get_x(bounds)) * step;

    /* An opaque image at full opacity is stores alone: each row is sampled straight
       into the target, with no run of colours on the stack and no look at each
       alpha. */
    const lh_bool_t direct =
        lh_ui_image_is_opaque(picture) && lh_ui_painter_soft_get_opacity(self) == 255U;
    lh_u32_t colours[LH_UI_PAINTER_SOFT_COVER_RUN];

    for (lh_s32_t y = top; y < bottom; ++y)
    {
        const lh_u32_t source_y =
            lh_cast_static(lh_u32_t, y - lh_math_rect_get_y(bounds)) * source_height / box_height;
        const lh_u32_t *source =
            lh_addr_of(lh_ui_image_get_pixels(picture)[source_y * source_width]);
        lh_u32_t *pixels = lh_ui_painter_soft_get_row_mut(self, y);

        if (direct)
        {
            lh_ui_painter_soft_sample_row(self, source, first, step,
                                          lh_cast_static(lh_u16_t, right - left),
                                          lh_addr_of(pixels[left]));
            continue;
        }
        lh_u32_t source_x = first;

        /* A run of the row is sampled into ARGB on the stack, then laid over in one
           call: an opaque pixel is stored, a clear one left, only the rest mixed. */
        for (lh_s32_t at = left; at < right; at += LH_UI_PAINTER_SOFT_COVER_RUN)
        {
            const lh_usize_t count =
                lh_cast_static(lh_usize_t, lh_math_min(right - at, LH_UI_PAINTER_SOFT_COVER_RUN));

            lh_ui_painter_soft_sample_row(self, source, source_x, step,
                                          lh_cast_static(lh_u16_t, count), colours);
            lh_pixel_span_blend_each_argb(lh_addr_of(pixels[at]), colours, count);
            source_x += lh_cast_static(lh_u32_t, count) * step;
        }
    }
}

lh_void
lh_ui_painter_soft_draw_run(lh_ui_painter_soft_t *self, const lh_font_t *font, const char *utf8,
                            lh_u16_t length, lh_s32_t x, lh_s32_t baseline,
                            const lh_math_rect_t *area, lh_u32_t rgb, lh_u32_t alpha)
{
    lh_s32_t pen = x;
    lh_usize_t offset = 0U;

    while (offset < length)
    {
        lh_u32_t code;
        lh_u32_t size;
        lh_u32_t index;

        if (!lh_str_utf8_try_decode(utf8, length, offset, lh_addr_of(code), lh_addr_of(size)))
        {
            ++offset;
            continue;
        }
        offset += size;
        if (code == lh_cast_static(lh_u32_t, lh_char_map_cr) ||
            !lh_font_find_index(font, code, lh_addr_of(index)))
        {
            continue;
        }
        lh_ui_painter_soft_draw_mask(self, lh_font_get_glyph_at(font, index), pen,
                                     baseline + lh_font_get_top_at(font, index), area, rgb, alpha);
        pen += lh_cast_static(lh_s32_t, lh_font_get_advance_at(font, index));
    }
}

lh_void
lh_ui_painter_soft_on_fill_rect(lh_void_ptr context, const lh_math_rect_t *bounds, lh_u32_t rgba)
{
    lh_ui_painter_soft_t *self = lh_ptr_cast(lh_ui_painter_soft_t, context);
    const lh_u32_t alpha = lh_ui_painter_soft_scale_alpha(self, lh_bit_and(rgba, 0xFFU));
    lh_math_rect_t area;

    if (alpha == 0U ||
        !lh_math_rect_try_get_intersection(bounds, lh_ui_painter_soft_get_clip(self), lh_addr_of(area)))
    {
        return;
    }
    lh_ui_painter_soft_fill_area(self, lh_addr_of(area), lh_bit_shr(rgba, 8), alpha);
}

lh_void
lh_ui_painter_soft_on_draw_text(lh_void_ptr context, const lh_math_rect_t *bounds, const char *utf8,
                                lh_u16_t length, lh_u16_t font, lh_u32_t rgba, lh_u8_t align)
{
    lh_ui_painter_soft_t *self = lh_ptr_cast(lh_ui_painter_soft_t, context);
    const lh_font_t *face = lh_ui_painter_soft_get_font(self, font);
    const lh_u32_t alpha = lh_ui_painter_soft_scale_alpha(self, lh_bit_and(rgba, 0xFFU));
    lh_math_rect_t area;

    if (lh_null_eq(face) || lh_null_eq(utf8) || length == 0U || alpha == 0U ||
        !lh_math_rect_try_get_intersection(bounds, lh_ui_painter_soft_get_clip(self), lh_addr_of(area)))
    {
        return;
    }
    const lh_s32_t line_height = lh_font_get_line_height(face);
    lh_s32_t lines = 1;

    for (lh_u16_t i = 0U; i < length; ++i)
    {
        lines += utf8[i] == lh_char_map_lf ? 1 : 0;
    }
    const lh_s32_t room = lh_math_rect_get_width(bounds);
    const lh_s32_t top =
        lh_math_rect_get_y(bounds) + (lh_math_rect_get_height(bounds) - lines * line_height) / 2;
    lh_u16_t start = 0U;

    for (lh_s32_t line = 0; line < lines; ++line)
    {
        lh_u16_t end = start;

        while (end < length && utf8[end] != lh_char_map_lf)
        {
            ++end;
        }
        const lh_u16_t count = lh_cast_static(lh_u16_t, end - start);
        lh_s32_t x = lh_math_rect_get_x(bounds);

        /* Only a centred or right-aligned line needs its width first. */
        if (align == LH_UI_TEXT_ALIGN_CENTER || align == LH_UI_TEXT_ALIGN_RIGHT)
        {
            const lh_s32_t width =
                lh_ui_painter_soft_get_run_width(face, lh_addr_of(utf8[start]), count);

            x += align == LH_UI_TEXT_ALIGN_CENTER ? (room - width) / 2 : room - width;
        }
        lh_ui_painter_soft_draw_run(self, face, lh_addr_of(utf8[start]), count, x,
                                    top + line * line_height + lh_font_get_ascent(face),
                                    lh_addr_of(area), lh_bit_shr(rgba, 8), alpha);
        start = lh_cast_static(lh_u16_t, end + 1U);
    }
}
