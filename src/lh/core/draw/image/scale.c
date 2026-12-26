/**
 * @file scale.c
 * @brief Implementation of `lh/core/draw/image/scale.h`.
 */

#include <lh/core/draw/image/scale.h>

#include <lh/core/util/return.h>

lh_u64_t
lh_draw_image_get_scale_overlap(lh_u32_t from, lh_u32_t from_size, lh_u32_t to, lh_u32_t to_size)
{
    const lh_u64_t from_begin = lh_cast_static(lh_u64_t, from) * to_size;
    const lh_u64_t to_begin = lh_cast_static(lh_u64_t, to) * from_size;
    const lh_u64_t begin = lh_math_max(from_begin, to_begin);
    const lh_u64_t end = lh_math_min(from_begin + to_size, to_begin + from_size);

    return end > begin ? end - begin : 0U;
}

lh_u32_t
lh_draw_image_get_scaled_color(const lh_draw_image_t *self, lh_u32_t x, lh_u32_t y, lh_u32_t width,
                               lh_u32_t height)
{
    const lh_u64_t from_width = lh_draw_image_get_width(self);
    const lh_u64_t from_height = lh_draw_image_get_height(self);
    const lh_u32_t left = lh_cast_static(lh_u32_t, x * from_width / width);
    const lh_u32_t top = lh_cast_static(lh_u32_t, y * from_height / height);
    const lh_u32_t right = lh_cast_static(lh_u32_t, ((x + 1U) * from_width - 1U) / width);
    const lh_u32_t bottom = lh_cast_static(lh_u32_t, ((y + 1U) * from_height - 1U) / height);
    const lh_usize_t stride = lh_draw_image_get_stride(self);
    const lh_byte_t *row = lh_draw_image_get_pixels(self) + top * stride +
                           lh_cast_static(lh_usize_t, left) * LH_DRAW_COLOR_PACKED_SIZE;

    lh_return_if(left == right && top == bottom, lh_draw_color_unpack(row));

    lh_u64_t red = 0U;
    lh_u64_t green = 0U;
    lh_u64_t blue = 0U;
    lh_u64_t alpha = 0U;

    for (lh_u32_t from_y = top; from_y <= bottom; ++from_y)
    {
        const lh_u64_t high = lh_draw_image_get_scale_overlap(
            from_y, lh_cast_static(lh_u32_t, from_height), y, height);
        const lh_byte_t *pixel = row;

        for (lh_u32_t from_x = left; from_x <= right; ++from_x)
        {
            const lh_u32_t color = lh_draw_color_unpack(pixel);
            const lh_u64_t weight = high *
                                    lh_draw_image_get_scale_overlap(
                                        from_x, lh_cast_static(lh_u32_t, from_width), x, width) *
                                    lh_draw_color_get_alpha(color);

            red += weight * lh_draw_color_get_red(color);
            green += weight * lh_draw_color_get_green(color);
            blue += weight * lh_draw_color_get_blue(color);
            alpha += weight;
            pixel += LH_DRAW_COLOR_PACKED_SIZE;
        }
        row += stride;
    }
    lh_return_if(alpha == 0U, 0U);
    /* A result pixel is the whole source wide and high in the units of the overlap. */
    return lh_draw_color_from_channels(
        lh_cast_static(lh_u8_t, lh_math_div_round(red, alpha)),
        lh_cast_static(lh_u8_t, lh_math_div_round(green, alpha)),
        lh_cast_static(lh_u8_t, lh_math_div_round(blue, alpha)),
        lh_cast_static(lh_u8_t, lh_math_div_round(alpha, from_width * from_height)));
}

lh_bool_t
lh_draw_image_try_scale(const lh_draw_image_t *self, lh_draw_target_t *out)
{
    const lh_math_size_t *size = lh_draw_target_get_size(out);
    const lh_math_scalar_t width = lh_math_size_get_width(size);
    const lh_math_scalar_t height = lh_math_size_get_height(size);

    lh_return_if(width <= 0 || height <= 0 || lh_draw_image_get_width(self) == 0U ||
                     lh_draw_image_get_height(self) == 0U ||
                     lh_null_eq(lh_draw_image_get_pixels(self)) ||
                     lh_null_eq(lh_draw_target_get_pixels(out)),
                 lh_bool_false);
    for (lh_math_scalar_t y = 0; y < height; ++y)
    {
        lh_byte_t *pixel = lh_draw_target_get_pixel_mut(out, 0, y);

        for (lh_math_scalar_t x = 0; x < width; ++x)
        {
            lh_draw_color_pack(lh_draw_image_get_scaled_color(self, lh_cast_static(lh_u32_t, x),
                                                              lh_cast_static(lh_u32_t, y),
                                                              lh_cast_static(lh_u32_t, width),
                                                              lh_cast_static(lh_u32_t, height)),
                               pixel);
            pixel += LH_DRAW_COLOR_PACKED_SIZE;
        }
    }
    return lh_bool_true;
}
