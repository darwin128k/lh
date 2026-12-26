/**
 * @file bmp.c
 * @brief Implementation of `lh/core/draw/bmp.h`.
 */

#include <lh/core/draw/bmp.h>

#include <lh/core/char/map.h>
#include <lh/core/size/limits.h>
#include <lh/core/util/interval.h>
#include <lh/core/util/return.h>

lh_u16_t
lh_draw_bmp_read_le16(const lh_byte_t *p)
{
    return lh_cast_static(lh_u16_t, p[0]) |
           lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, p[1]) << 8U);
}

lh_u32_t
lh_draw_bmp_read_le32(const lh_byte_t *p)
{
    return lh_cast_static(lh_u32_t, p[0]) | (lh_cast_static(lh_u32_t, p[1]) << 8U) |
           (lh_cast_static(lh_u32_t, p[2]) << 16U) | (lh_cast_static(lh_u32_t, p[3]) << 24U);
}

lh_bool_t
lh_draw_bmp_parse_header(const lh_byte_t *data, lh_usize_t size, lh_u32_t *out_width,
                         lh_u32_t *out_height, lh_bool_t *out_top_down, lh_u16_t *out_bpp,
                         lh_usize_t *out_pixel_offset)
{
    lh_return_if(lh_null_eq(data) || size < 54U, lh_bool_false);
    lh_return_if(data[0] != lh_cast_static(lh_byte_t, lh_char_map_capital_b) ||
                     data[1] != lh_cast_static(lh_byte_t, lh_char_map_capital_m),
                 lh_bool_false);

    const lh_u32_t pixel_offset = lh_draw_bmp_read_le32(data + 10U);
    const lh_u32_t dib_size = lh_draw_bmp_read_le32(data + 14U);
    lh_return_if(dib_size < 40U || pixel_offset < 14U + dib_size || pixel_offset > size,
                 lh_bool_false);

    const lh_s32_t raw_w = lh_cast_static(lh_s32_t, lh_draw_bmp_read_le32(data + 18U));
    const lh_s32_t raw_h = lh_cast_static(lh_s32_t, lh_draw_bmp_read_le32(data + 22U));
    lh_return_if(raw_w <= 0 || raw_h == 0 || raw_h == LH_S32_T_MIN, lh_bool_false);

    const lh_u16_t planes = lh_draw_bmp_read_le16(data + 26U);
    const lh_u16_t bpp = lh_draw_bmp_read_le16(data + 28U);
    const lh_u32_t compression = lh_draw_bmp_read_le32(data + 30U);
    lh_return_if(planes != 1U, lh_bool_false);
    lh_return_if(bpp != 24U && bpp != 32U, lh_bool_false);
    lh_return_if(compression != 0U && !(bpp == 32U && compression == 3U), lh_bool_false);

    *out_width = lh_cast_static(lh_u32_t, raw_w);
    *out_height = lh_cast_static(lh_u32_t, raw_h < 0 ? -raw_h : raw_h);
    *out_top_down = raw_h < 0;
    *out_bpp = bpp;
    *out_pixel_offset = pixel_offset;
    return lh_bool_true;
}

lh_bool_t
lh_draw_bmp_try_probe(const lh_byte_t *data, lh_usize_t size, lh_u32_t *out_width,
                      lh_u32_t *out_height)
{
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    lh_bool_t top_down = lh_bool_false;
    lh_u16_t bpp = 0U;
    lh_usize_t offset = 0U;
    lh_return_ifn(lh_draw_bmp_parse_header(data, size, lh_addr_of(w), lh_addr_of(h),
                                           lh_addr_of(top_down), lh_addr_of(bpp),
                                           lh_addr_of(offset)),
                  lh_bool_false);
    if (lh_null_ne(out_width))
    {
        *out_width = w;
    }
    if (lh_null_ne(out_height))
    {
        *out_height = h;
    }
    return lh_bool_true;
}

lh_bool_t
lh_draw_bmp_try_decode(const lh_byte_t *data, lh_usize_t size, lh_byte_t *out_rgba,
                       lh_usize_t out_capacity, lh_u32_t *out_width, lh_u32_t *out_height)
{
    lh_return_if(lh_null_eq(out_rgba), lh_bool_false);

    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    lh_bool_t top_down = lh_bool_false;
    lh_u16_t bpp = 0U;
    lh_usize_t pixel_offset = 0U;
    lh_return_ifn(lh_draw_bmp_parse_header(data, size, lh_addr_of(w), lh_addr_of(h),
                                           lh_addr_of(top_down), lh_addr_of(bpp),
                                           lh_addr_of(pixel_offset)),
                  lh_bool_false);

    lh_return_if(lh_interval_closed_is_mul_overflow(w, h, 0U, LH_USIZE_T_MAX) ||
                     lh_interval_closed_is_mul_overflow(lh_cast_static(lh_usize_t, w) * h, 4U, 0U,
                                                        LH_USIZE_T_MAX),
                 lh_bool_false);
    const lh_usize_t pixels_count = lh_cast_static(lh_usize_t, w) * h;
    const lh_usize_t out_bytes = pixels_count * 4U;
    lh_return_if(out_capacity < out_bytes, lh_bool_false);

    const lh_usize_t bytes_per_pixel = bpp / 8U;
    const lh_usize_t src_row_stride =
        ((lh_cast_static(lh_usize_t, w) * bytes_per_pixel + 3U) / 4U) * 4U;
    lh_return_if(lh_interval_closed_is_mul_overflow(src_row_stride, h, 0U, LH_USIZE_T_MAX),
                 lh_bool_false);
    const lh_usize_t needed_src = src_row_stride * h;
    lh_return_if(size - pixel_offset < needed_src, lh_bool_false);

    const lh_usize_t dst_row_stride = lh_cast_static(lh_usize_t, w) * 4U;
    for (lh_u32_t y = 0U; y < h; ++y)
    {
        const lh_u32_t src_y = top_down ? y : (h - 1U - y);
        const lh_byte_t *src = data + pixel_offset + lh_cast_static(lh_usize_t, src_y) * src_row_stride;
        lh_byte_t *dst = out_rgba + lh_cast_static(lh_usize_t, y) * dst_row_stride;

        if (bpp == 24U)
        {
            for (lh_u32_t x = 0U; x < w; ++x)
            {
                dst[0] = src[2];
                dst[1] = src[1];
                dst[2] = src[0];
                dst[3] = 0xFFU;
                src += 3U;
                dst += 4U;
            }
        }
        else
        {
            for (lh_u32_t x = 0U; x < w; ++x)
            {
                dst[0] = src[2];
                dst[1] = src[1];
                dst[2] = src[0];
                dst[3] = src[3];
                src += 4U;
                dst += 4U;
            }
        }
    }

    if (lh_null_ne(out_width))
    {
        *out_width = w;
    }
    if (lh_null_ne(out_height))
    {
        *out_height = h;
    }
    return lh_bool_true;
}
