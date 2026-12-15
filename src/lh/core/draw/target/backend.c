/**
 * @file backend.c
 * @brief The memory target as a backend of the machine.
 */

#include <lh/core/draw/target/backend.h>

lh_void
lh_draw_target_backend_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_draw_target_fill_rect(lh_cast_static(lh_draw_target_t *, context), rect, color);
}

lh_void
lh_draw_target_backend_blit(lh_ptr context, const lh_draw_image_t *image, const lh_math_rect_t *src,
                            const lh_math_rect_t *dst)
{
    lh_draw_target_t *target = lh_cast_static(lh_draw_target_t *, context);
    lh_math_rect_t bounds;
    lh_draw_target_get_bounds(target, lh_addr_of(bounds));
    lh_math_rect_t cut;
    if (!lh_math_rect_try_get_intersection(dst, lh_addr_of(bounds), lh_addr_of(cut)))
    {
        return;
    }

    const lh_math_scalar_t source_x =
        lh_math_rect_get_x(src) + (lh_math_rect_get_x(lh_addr_of(cut)) - lh_math_rect_get_x(dst));
    const lh_math_scalar_t source_y =
        lh_math_rect_get_y(src) + (lh_math_rect_get_y(lh_addr_of(cut)) - lh_math_rect_get_y(dst));
    const lh_math_scalar_t width = lh_math_rect_get_width(lh_addr_of(cut));
    const lh_math_scalar_t height = lh_math_rect_get_height(lh_addr_of(cut));
    const lh_math_scalar_t target_x = lh_math_rect_get_x(lh_addr_of(cut));
    const lh_math_scalar_t target_y = lh_math_rect_get_y(lh_addr_of(cut));
    const lh_byte_t *pixels = lh_draw_image_get_pixels(image);
    const lh_usize_t stride = lh_draw_image_get_stride(image);
    for (lh_math_scalar_t y = 0; y < height; ++y)
    {
        for (lh_math_scalar_t x = 0; x < width; ++x)
        {
            const lh_byte_t *source = lh_ptr_add_by_offset(
                lh_byte_t, pixels,
                lh_cast_static(lh_usize_t, source_y + y) * stride +
                    lh_cast_static(lh_usize_t, source_x + x) * LH_DRAW_COLOR_PACKED_SIZE);
            const lh_u32_t color = lh_draw_color_unpack(source);
            lh_math_rect_t pixel = {0};
            lh_math_rect_init(&pixel, target_x + x, target_y + y, 1, 1);
            lh_draw_target_fill_rect(target, lh_addr_of(pixel), color);
        }
    }
}

lh_void
lh_draw_target_backend_init(lh_draw_backend_t *backend)
{
    lh_draw_backend_init(backend);
    lh_draw_backend_set_fill_rect(backend, lh_draw_target_backend_fill_rect);
    lh_draw_backend_set_blit(backend, lh_draw_target_backend_blit);
}
