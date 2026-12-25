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
    const lh_usize_t src_stride = lh_draw_image_get_stride(image);
    const lh_usize_t dst_stride = lh_draw_target_get_stride(target);
    const lh_byte_t *src_row =
        lh_ptr_add_by_offset(const lh_byte_t, lh_draw_image_get_pixels(image),
                             lh_cast_static(lh_usize_t, source_y) * src_stride +
                                 lh_cast_static(lh_usize_t, source_x) * LH_DRAW_COLOR_PACKED_SIZE);
    lh_byte_t *dst_row = lh_draw_target_get_pixel_mut(target, target_x, target_y);

    for (lh_math_scalar_t y = 0; y < height; ++y)
    {
        for (lh_math_scalar_t x = 0; x < width; ++x)
        {
            const lh_usize_t col = lh_cast_static(lh_usize_t, x) * LH_DRAW_COLOR_PACKED_SIZE;
            const lh_u32_t color =
                lh_draw_color_unpack(lh_ptr_add_by_offset(const lh_byte_t, src_row, col));
            const lh_u8_t alpha = lh_draw_color_get_alpha(color);
            if (lh_math_eq(alpha, 0U))
            {
                continue;
            }
            lh_byte_t *px = lh_ptr_add_by_offset(lh_byte_t, dst_row, col);
            if (lh_math_eq(alpha, LH_DRAW_COLOR_OPAQUE))
            {
                lh_draw_color_pack(color, px);
                continue;
            }
            lh_draw_color_pack(lh_draw_color_blend_over(lh_draw_color_unpack(px), color), px);
        }
        src_row = lh_ptr_add_by_offset(const lh_byte_t, src_row, src_stride);
        dst_row = lh_ptr_add_by_offset(lh_byte_t, dst_row, dst_stride);
    }
}

lh_void
lh_draw_target_backend_blit_mask(lh_ptr context, const lh_draw_mask_t *mask,
                                 const lh_math_rect_t *src, const lh_math_rect_t *dst,
                                 lh_u32_t color)
{
    lh_draw_target_t *target = lh_cast_static(lh_draw_target_t *, context);
    lh_math_rect_t bounds;
    lh_draw_target_get_bounds(target, lh_addr_of(bounds));
    lh_math_rect_t cut;
    if (!lh_math_rect_try_get_intersection(dst, lh_addr_of(bounds), lh_addr_of(cut)))
    {
        return;
    }

    const lh_u8_t base_alpha = lh_draw_color_get_alpha(color);
    if (lh_math_eq(base_alpha, 0U))
    {
        return;
    }

    const lh_u32_t rgb =
        lh_bit_and(color, lh_bit_not(lh_cast_static(lh_u32_t, LH_DRAW_COLOR_OPAQUE)));
    const lh_math_scalar_t source_x =
        lh_math_rect_get_x(src) + (lh_math_rect_get_x(lh_addr_of(cut)) - lh_math_rect_get_x(dst));
    const lh_math_scalar_t source_y =
        lh_math_rect_get_y(src) + (lh_math_rect_get_y(lh_addr_of(cut)) - lh_math_rect_get_y(dst));
    const lh_math_scalar_t width = lh_math_rect_get_width(lh_addr_of(cut));
    const lh_math_scalar_t height = lh_math_rect_get_height(lh_addr_of(cut));
    const lh_math_scalar_t target_x = lh_math_rect_get_x(lh_addr_of(cut));
    const lh_math_scalar_t target_y = lh_math_rect_get_y(lh_addr_of(cut));
    const lh_usize_t src_stride = lh_draw_mask_get_stride(mask);
    const lh_usize_t dst_stride = lh_draw_target_get_stride(target);
    const lh_byte_t *src_row = lh_ptr_add_by_offset(
        const lh_byte_t, lh_draw_mask_get_pixels(mask),
        lh_cast_static(lh_usize_t, source_y) * src_stride + lh_cast_static(lh_usize_t, source_x));
    lh_byte_t *dst_row = lh_draw_target_get_pixel_mut(target, target_x, target_y);
    const lh_bool_t opaque_tint = lh_math_eq(base_alpha, LH_DRAW_COLOR_OPAQUE);

    for (lh_math_scalar_t y = 0; y < height; ++y)
    {
        for (lh_math_scalar_t x = 0; x < width; ++x)
        {
            const lh_byte_t coverage = src_row[x];
            if (lh_math_eq(coverage, 0U))
            {
                continue;
            }
            lh_byte_t *px = lh_ptr_add_by_offset(
                lh_byte_t, dst_row, lh_cast_static(lh_usize_t, x) * LH_DRAW_COLOR_PACKED_SIZE);
            if (opaque_tint && lh_math_eq(coverage, LH_DRAW_COLOR_OPAQUE))
            {
                lh_draw_color_pack(color, px);
                continue;
            }
            const lh_u8_t effective_alpha =
                opaque_tint ? coverage
                            : lh_cast_static(
                                  lh_u8_t, lh_math_div_round(lh_cast_static(lh_u32_t, base_alpha) *
                                                                 lh_cast_static(lh_u32_t, coverage),
                                                             LH_DRAW_COLOR_OPAQUE));
            if (lh_math_eq(effective_alpha, 0U))
            {
                continue;
            }
            const lh_u32_t src_color = lh_bit_or(rgb, lh_cast_static(lh_u32_t, effective_alpha));
            lh_draw_color_pack(lh_draw_color_blend_over(lh_draw_color_unpack(px), src_color), px);
        }
        src_row = lh_ptr_add_by_offset(const lh_byte_t, src_row, src_stride);
        dst_row = lh_ptr_add_by_offset(lh_byte_t, dst_row, dst_stride);
    }
}

lh_void
lh_draw_target_backend_fill_round(lh_ptr context, const lh_math_rect_t *rect,
                                  const lh_math_rect_t *clip, lh_u16_t radius, lh_u32_t color)
{
    lh_draw_target_t *target = lh_cast_static(lh_draw_target_t *, context);
    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(rect);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    const lh_math_scalar_t r =
        lh_math_min(lh_cast_static(lh_math_scalar_t, radius), lh_math_min(w, h) / 2);
    if (lh_math_le(r, 0))
    {
        lh_draw_target_fill_rect(target, clip, color);
        return;
    }

    if (lh_math_gt(h, 2 * r))
    {
        lh_math_rect_t mid;
        lh_math_rect_t band;
        lh_math_rect_init(lh_addr_of(mid), x, y + r, w, h - 2 * r);
        if (lh_math_rect_try_get_intersection(lh_addr_of(mid), clip, lh_addr_of(band)))
        {
            lh_draw_target_fill_rect(target, lh_addr_of(band), color);
        }
    }

    const lh_s64_t r2_4 = lh_cast_static(lh_s64_t, 4) * r * r;
    lh_math_scalar_t dx = 0;
    for (lh_math_scalar_t dy = 0; dy < r; ++dy)
    {
        const lh_s64_t dy_c = 2 * (r - 1 - dy) + 1;
        const lh_s64_t dy_sq = dy_c * dy_c;
        while (lh_math_lt(dx + 1, r))
        {
            const lh_s64_t next_dx = 2 * (dx + 1) + 1;
            if (lh_math_gt(next_dx * next_dx + dy_sq, r2_4))
            {
                break;
            }
            ++dx;
        }
        const lh_math_scalar_t inset = r - 1 - dx;
        const lh_math_scalar_t span_w = w - 2 * inset;
        if (lh_math_gt(span_w, 0))
        {
            lh_math_rect_t row;
            lh_math_rect_t band;
            lh_math_rect_init(lh_addr_of(row), x + inset, y + dy, span_w, 1);
            if (lh_math_rect_try_get_intersection(lh_addr_of(row), clip, lh_addr_of(band)))
            {
                lh_draw_target_fill_rect(target, lh_addr_of(band), color);
            }
            lh_math_rect_init(lh_addr_of(row), x + inset, y + h - 1 - dy, span_w, 1);
            if (lh_math_rect_try_get_intersection(lh_addr_of(row), clip, lh_addr_of(band)))
            {
                lh_draw_target_fill_rect(target, lh_addr_of(band), color);
            }
        }
    }
}

lh_void
lh_draw_target_backend_fill_round_aa(lh_ptr context, const lh_math_rect_t *rect,
                                     const lh_math_rect_t *clip, lh_u16_t radius, lh_u32_t color)
{
    lh_draw_target_t *target = lh_cast_static(lh_draw_target_t *, context);
    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(rect);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    const lh_math_scalar_t r =
        lh_math_min(lh_cast_static(lh_math_scalar_t, radius), lh_math_min(w, h) / 2);
    if (lh_math_le(r, 0))
    {
        lh_draw_target_fill_rect(target, clip, color);
        return;
    }

    const lh_u32_t base_alpha = lh_bit_and(color, 0xFFU);
    if (base_alpha == 0U)
    {
        return;
    }
    const lh_u32_t rgb = lh_bit_and(color, 0xFFFFFF00U);

    if (lh_math_gt(h, 2 * r))
    {
        lh_math_rect_t mid;
        lh_math_rect_t band;
        lh_math_rect_init(lh_addr_of(mid), x, y + r, w, h - 2 * r);
        if (lh_math_rect_try_get_intersection(lh_addr_of(mid), clip, lh_addr_of(band)))
        {
            lh_draw_target_fill_rect(target, lh_addr_of(band), color);
        }
    }

    const lh_s64_t r2_4 = lh_cast_static(lh_s64_t, 4) * r * r;
    const lh_s64_t r2_64 = lh_cast_static(lh_s64_t, 64) * r * r;

    for (lh_math_scalar_t dy = 0; dy < r; ++dy)
    {
        const lh_math_scalar_t iy = r - 1 - dy;
        const lh_s64_t cy_in = 2 * iy + 2;
        const lh_s64_t cy_in_sq = cy_in * cy_in;
        const lh_s64_t cy_out = 2 * iy;
        const lh_s64_t cy_out_sq = cy_out * cy_out;

        lh_math_scalar_t inner_dx = -1;
        while (lh_math_lt(inner_dx + 1, r))
        {
            const lh_s64_t cx_in = 2 * (inner_dx + 1) + 2;
            if (lh_math_gt(cx_in * cx_in + cy_in_sq, r2_4))
            {
                break;
            }
            ++inner_dx;
        }

        const lh_math_scalar_t inner_inset = r - 1 - inner_dx;
        const lh_math_scalar_t span_w = w - 2 * inner_inset;
        const lh_math_scalar_t top_y = y + dy;
        const lh_math_scalar_t bot_y = y + h - 1 - dy;

        if (lh_math_gt(span_w, 0))
        {
            lh_math_rect_t row;
            lh_math_rect_t band;
            lh_math_rect_init(lh_addr_of(row), x + inner_inset, top_y, span_w, 1);
            if (lh_math_rect_try_get_intersection(lh_addr_of(row), clip, lh_addr_of(band)))
            {
                lh_draw_target_fill_rect(target, lh_addr_of(band), color);
            }
            lh_math_rect_init(lh_addr_of(row), x + inner_inset, bot_y, span_w, 1);
            if (lh_math_rect_try_get_intersection(lh_addr_of(row), clip, lh_addr_of(band)))
            {
                lh_draw_target_fill_rect(target, lh_addr_of(band), color);
            }
        }

        for (lh_math_scalar_t ix = inner_dx + 1; ix < r; ++ix)
        {
            const lh_s64_t cx_out = 2 * ix;
            if (lh_math_ge(cx_out * cx_out + cy_out_sq, r2_4))
            {
                break;
            }

            lh_u32_t cov = 0U;
            for (lh_s64_t sy = 1; sy <= 7; sy += 2)
            {
                const lh_s64_t dy8 = 8 * iy + sy;
                const lh_s64_t dy8_sq = dy8 * dy8;
                for (lh_s64_t sx = 1; sx <= 7; sx += 2)
                {
                    const lh_s64_t dx8 = 8 * ix + sx;
                    if (dx8 * dx8 + dy8_sq <= r2_64)
                    {
                        ++cov;
                    }
                }
            }

            if (cov == 0U)
            {
                continue;
            }

            const lh_u32_t aa_alpha = (base_alpha * cov + 8U) / 16U;
            if (aa_alpha == 0U)
            {
                continue;
            }
            const lh_u32_t aa_color = lh_bit_or(rgb, aa_alpha);
            const lh_math_scalar_t lx = x + (r - 1 - ix);
            const lh_math_scalar_t rx = x + w - r + ix;

            lh_math_rect_t px_rect;
            lh_math_rect_t cut;
            lh_math_rect_init(lh_addr_of(px_rect), lx, top_y, 1, 1);
            if (lh_math_rect_try_get_intersection(lh_addr_of(px_rect), clip, lh_addr_of(cut)))
            {
                lh_draw_target_fill_rect(target, lh_addr_of(cut), aa_color);
            }
            if (rx != lx)
            {
                lh_math_rect_init(lh_addr_of(px_rect), rx, top_y, 1, 1);
                if (lh_math_rect_try_get_intersection(lh_addr_of(px_rect), clip, lh_addr_of(cut)))
                {
                    lh_draw_target_fill_rect(target, lh_addr_of(cut), aa_color);
                }
            }
            if (bot_y != top_y)
            {
                lh_math_rect_init(lh_addr_of(px_rect), lx, bot_y, 1, 1);
                if (lh_math_rect_try_get_intersection(lh_addr_of(px_rect), clip, lh_addr_of(cut)))
                {
                    lh_draw_target_fill_rect(target, lh_addr_of(cut), aa_color);
                }
                if (rx != lx)
                {
                    lh_math_rect_init(lh_addr_of(px_rect), rx, bot_y, 1, 1);
                    if (lh_math_rect_try_get_intersection(lh_addr_of(px_rect), clip,
                                                          lh_addr_of(cut)))
                    {
                        lh_draw_target_fill_rect(target, lh_addr_of(cut), aa_color);
                    }
                }
            }
        }
    }
}

lh_void
lh_draw_target_backend_border(lh_ptr context, const lh_math_rect_t *rect,
                              const lh_math_rect_t *clip, lh_u16_t thickness, lh_u32_t color)
{
    if (thickness == 0U)
    {
        return;
    }

    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(rect);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    if (w <= 0 || h <= 0)
    {
        return;
    }

    lh_draw_target_t *target = lh_cast_static(lh_draw_target_t *, context);
    const lh_math_scalar_t t = lh_cast_static(lh_math_scalar_t, thickness);
    const lh_math_scalar_t top_h = (t < h) ? t : h;
    lh_math_rect_t strip;
    lh_math_rect_t cut;

    lh_math_rect_init(lh_addr_of(strip), x, y, w, top_h);
    if (lh_math_rect_try_get_intersection(lh_addr_of(strip), clip, lh_addr_of(cut)))
    {
        lh_draw_target_fill_rect(target, lh_addr_of(cut), color);
    }

    const lh_math_scalar_t rem_h = h - top_h;
    if (rem_h <= 0)
    {
        return;
    }

    const lh_math_scalar_t bot_h = (t < rem_h) ? t : rem_h;
    lh_math_rect_init(lh_addr_of(strip), x, y + h - bot_h, w, bot_h);
    if (lh_math_rect_try_get_intersection(lh_addr_of(strip), clip, lh_addr_of(cut)))
    {
        lh_draw_target_fill_rect(target, lh_addr_of(cut), color);
    }

    const lh_math_scalar_t mid_h = rem_h - bot_h;
    if (mid_h <= 0)
    {
        return;
    }

    const lh_math_scalar_t left_w = (t < w) ? t : w;
    lh_math_rect_init(lh_addr_of(strip), x, y + top_h, left_w, mid_h);
    if (lh_math_rect_try_get_intersection(lh_addr_of(strip), clip, lh_addr_of(cut)))
    {
        lh_draw_target_fill_rect(target, lh_addr_of(cut), color);
    }

    const lh_math_scalar_t rem_w = w - left_w;
    if (rem_w <= 0)
    {
        return;
    }

    const lh_math_scalar_t right_w = (t < rem_w) ? t : rem_w;
    lh_math_rect_init(lh_addr_of(strip), x + w - right_w, y + top_h, right_w, mid_h);
    if (lh_math_rect_try_get_intersection(lh_addr_of(strip), clip, lh_addr_of(cut)))
    {
        lh_draw_target_fill_rect(target, lh_addr_of(cut), color);
    }
}

lh_void
lh_draw_target_backend_init(lh_draw_backend_t *backend)
{
    lh_draw_backend_init(backend);
    lh_draw_backend_set_fill_rect(backend, lh_draw_target_backend_fill_rect);
    lh_draw_backend_set_blit(backend, lh_draw_target_backend_blit);
    lh_draw_backend_set_blit_mask(backend, lh_draw_target_backend_blit_mask);
    lh_draw_backend_set_fill_round(backend, lh_draw_target_backend_fill_round);
    lh_draw_backend_set_border(backend, lh_draw_target_backend_border);
}

lh_void
lh_draw_target_backend_init_aa(lh_draw_backend_t *backend)
{
    lh_draw_target_backend_init(backend);
    lh_draw_backend_set_fill_round(backend, lh_draw_target_backend_fill_round_aa);
}
