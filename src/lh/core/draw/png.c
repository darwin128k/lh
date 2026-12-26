/**
 * @file png.c
 * @brief Implementation of `lh/core/draw/png.h`.
 */

#include <lh/core/draw/png.h>

#include <lh/core/array.h>
#include <lh/core/compress/deflate.h>
#include <lh/core/hash/crc.h>
#include <lh/core/util/interval.h>
#include <lh/core/memory/std.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/return.h>

lh_u32_t
lh_draw_png_read_be32(const lh_byte_t *p)
{
    return (lh_cast_static(lh_u32_t, p[0]) << 24U) | (lh_cast_static(lh_u32_t, p[1]) << 16U) |
           (lh_cast_static(lh_u32_t, p[2]) << 8U) | lh_cast_static(lh_u32_t, p[3]);
}

lh_bool_t
lh_draw_png_tag_equals(const lh_byte_t *tag, lh_byte_t c0, lh_byte_t c1, lh_byte_t c2,
                       lh_byte_t c3)
{
    return tag[0] == c0 && tag[1] == c1 && tag[2] == c2 && tag[3] == c3;
}

lh_usize_t
lh_draw_png_channels(lh_byte_t color_type)
{
    switch (color_type)
    {
    case 0U:
        return 1U;
    case 2U:
        return 3U;
    case 3U:
        return 1U;
    case 4U:
        return 2U;
    case 6U:
        return 4U;
    default:
        return 0U;
    }
}

lh_bool_t
lh_draw_png_parse_ihdr(const lh_byte_t *data, lh_usize_t size, lh_u32_t *out_width,
                       lh_u32_t *out_height, lh_byte_t *out_color_type)
{
    static const lh_byte_t sig[8] = {0x89U, 0x50U, 0x4EU, 0x47U, 0x0DU, 0x0AU, 0x1AU, 0x0AU};
    lh_return_if(lh_null_eq(data) || size < 33U, lh_bool_false);
    lh_return_if(lh_memory_std_compare(data, sig, 8U) != 0, lh_bool_false);

    const lh_byte_t *ihdr = data + 8U;
    const lh_u32_t len = lh_draw_png_read_be32(ihdr);
    lh_return_if(len != 13U || !lh_draw_png_tag_equals(ihdr + 4U, 'I', 'H', 'D', 'R'),
                 lh_bool_false);

    const lh_u32_t expected_crc = lh_draw_png_read_be32(ihdr + 21U);
    const lh_u32_t actual_crc = lh_hash_crc32_update(0U, ihdr + 4U, 17U);
    lh_return_if(expected_crc != actual_crc, lh_bool_false);

    const lh_byte_t *p = ihdr + 8U;
    const lh_u32_t w = lh_draw_png_read_be32(p);
    const lh_u32_t h = lh_draw_png_read_be32(p + 4U);
    const lh_byte_t bit_depth = p[8];
    const lh_byte_t color_type = p[9];
    const lh_byte_t compression = p[10];
    const lh_byte_t filter = p[11];
    const lh_byte_t interlace = p[12];

    lh_return_if(w == 0U || h == 0U || bit_depth != 8U, lh_bool_false);
    lh_return_if(lh_draw_png_channels(color_type) == 0U, lh_bool_false);
    lh_return_if(compression != 0U || filter != 0U || interlace != 0U, lh_bool_false);

    *out_width = w;
    *out_height = h;
    *out_color_type = color_type;
    return lh_bool_true;
}

lh_bool_t
lh_draw_png_try_probe(const lh_byte_t *data, lh_usize_t size, lh_u32_t *out_width,
                      lh_u32_t *out_height)
{
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    lh_byte_t color_type = 0U;
    lh_return_ifn(
        lh_draw_png_parse_ihdr(data, size, lh_addr_of(w), lh_addr_of(h), lh_addr_of(color_type)),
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

lh_byte_t
lh_draw_png_paeth(lh_byte_t a, lh_byte_t b, lh_byte_t c)
{
    const lh_s32_t p = lh_cast_static(lh_s32_t, a) + lh_cast_static(lh_s32_t, b) -
                       lh_cast_static(lh_s32_t, c);
    const lh_s32_t pa = lh_math_abs(p - lh_cast_static(lh_s32_t, a));
    const lh_s32_t pb = lh_math_abs(p - lh_cast_static(lh_s32_t, b));
    const lh_s32_t pc = lh_math_abs(p - lh_cast_static(lh_s32_t, c));
    if (pa <= pb && pa <= pc)
    {
        return a;
    }
    return pb <= pc ? b : c;
}

lh_bool_t
lh_draw_png_try_unfilter_row(lh_byte_t filter, lh_byte_t *row, const lh_byte_t *prev_row,
                             lh_usize_t row_bytes, lh_usize_t bpp)
{
    switch (filter)
    {
    case 0U:
        return lh_bool_true;
    case 1U:
        if (bpp == 4U)
        {
            for (lh_usize_t i = 4U; i < row_bytes; i += 4U)
            {
                row[i] = lh_cast_static(lh_byte_t, row[i] + row[i - 4U]);
                row[i + 1U] = lh_cast_static(lh_byte_t, row[i + 1U] + row[i - 3U]);
                row[i + 2U] = lh_cast_static(lh_byte_t, row[i + 2U] + row[i - 2U]);
                row[i + 3U] = lh_cast_static(lh_byte_t, row[i + 3U] + row[i - 1U]);
            }
        }
        else
        {
            for (lh_usize_t i = bpp; i < row_bytes; ++i)
            {
                row[i] = lh_cast_static(lh_byte_t, row[i] + row[i - bpp]);
            }
        }
        return lh_bool_true;
    case 2U:
        if (lh_null_ne(prev_row))
        {
            for (lh_usize_t i = 0U; i < row_bytes; ++i)
            {
                row[i] = lh_cast_static(lh_byte_t, row[i] + prev_row[i]);
            }
        }
        return lh_bool_true;
    case 3U:
        for (lh_usize_t i = 0U; i < row_bytes; ++i)
        {
            const lh_u32_t left = i >= bpp ? row[i - bpp] : 0U;
            const lh_u32_t up = lh_null_ne(prev_row) ? prev_row[i] : 0U;
            row[i] = lh_cast_static(lh_byte_t, row[i] + ((left + up) >> 1U));
        }
        return lh_bool_true;
    case 4U:
        for (lh_usize_t i = 0U; i < row_bytes; ++i)
        {
            const lh_byte_t a = i >= bpp ? row[i - bpp] : 0U;
            const lh_byte_t b = lh_null_ne(prev_row) ? prev_row[i] : 0U;
            const lh_byte_t c = (i >= bpp && lh_null_ne(prev_row)) ? prev_row[i - bpp] : 0U;
            row[i] = lh_cast_static(lh_byte_t, row[i] + lh_draw_png_paeth(a, b, c));
        }
        return lh_bool_true;
    default:
        return lh_bool_false;
    }
}

lh_void
lh_draw_png_row_to_rgba(const lh_byte_t *row, lh_byte_t *dst, lh_u32_t width,
                        lh_byte_t color_type, const lh_byte_t *palette, lh_usize_t palette_len,
                        const lh_byte_t *trns, lh_usize_t trns_len)
{
    switch (color_type)
    {
    case 0U:
        for (lh_u32_t x = 0U; x < width; ++x)
        {
            const lh_byte_t g = row[x];
            dst[0] = g;
            dst[1] = g;
            dst[2] = g;
            dst[3] = 0xFFU;
            dst += 4U;
        }
        break;
    case 2U:
        for (lh_u32_t x = 0U; x < width; ++x)
        {
            dst[0] = row[0];
            dst[1] = row[1];
            dst[2] = row[2];
            dst[3] = 0xFFU;
            row += 3U;
            dst += 4U;
        }
        break;
    case 3U:
        for (lh_u32_t x = 0U; x < width; ++x)
        {
            const lh_usize_t idx = row[x];
            if (idx < palette_len)
            {
                dst[0] = palette[idx * 3U];
                dst[1] = palette[idx * 3U + 1U];
                dst[2] = palette[idx * 3U + 2U];
                dst[3] = idx < trns_len ? trns[idx] : 0xFFU;
            }
            else
            {
                dst[0] = 0U;
                dst[1] = 0U;
                dst[2] = 0U;
                dst[3] = 0xFFU;
            }
            dst += 4U;
        }
        break;
    case 4U:
        for (lh_u32_t x = 0U; x < width; ++x)
        {
            dst[0] = row[0];
            dst[1] = row[0];
            dst[2] = row[0];
            dst[3] = row[1];
            row += 2U;
            dst += 4U;
        }
        break;
    case 6U:
        lh_memory_std_copy(dst, row, lh_cast_static(lh_usize_t, width) * 4U);
        break;
    default:
        break;
    }
}

lh_bool_t
lh_draw_png_try_decode(const lh_byte_t *data, lh_usize_t size, lh_byte_t *out_rgba,
                       lh_usize_t out_capacity, lh_u32_t *out_width, lh_u32_t *out_height)
{
    lh_return_if(lh_null_eq(out_rgba), lh_bool_false);

    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    lh_byte_t color_type = 0U;
    lh_return_ifn(
        lh_draw_png_parse_ihdr(data, size, lh_addr_of(w), lh_addr_of(h), lh_addr_of(color_type)),
        lh_bool_false);

    const lh_usize_t bpp = lh_draw_png_channels(color_type);
    lh_return_if(lh_interval_closed_is_mul_overflow(w, h, 0U, LH_USIZE_T_MAX) ||
                     lh_interval_closed_is_mul_overflow(lh_cast_static(lh_usize_t, w) * h, 4U, 0U,
                                                        LH_USIZE_T_MAX),
                 lh_bool_false);
    const lh_usize_t out_bytes = lh_cast_static(lh_usize_t, w) * h * 4U;
    lh_return_if(out_capacity < out_bytes, lh_bool_false);

    const lh_usize_t row_bytes = lh_cast_static(lh_usize_t, w) * bpp;
    const lh_usize_t scan_stride = row_bytes + 1U;
    lh_return_if(lh_interval_closed_is_mul_overflow(scan_stride, h, 0U, LH_USIZE_T_MAX),
                 lh_bool_false);
    const lh_usize_t raw_bytes = scan_stride * h;

    const lh_byte_t *palette = lh_null;
    lh_usize_t palette_len = 0U;
    const lh_byte_t *trns = lh_null;
    lh_usize_t trns_len = 0U;

    const lh_byte_t *single_idat = lh_null;
    lh_usize_t single_idat_len = 0U;
    lh_array_t idat_buf;
    lh_array_init(lh_addr_of(idat_buf), sizeof(lh_byte_t));
    lh_bool_t seen_iend = lh_bool_false;
    lh_bool_t ok = lh_bool_true;

    lh_usize_t pos = 33U;
    while (pos < size && !seen_iend)
    {
        if (size - pos < 12U)
        {
            ok = lh_bool_false;
            break;
        }
        const lh_u32_t clen = lh_draw_png_read_be32(data + pos);
        const lh_byte_t *ctype = data + pos + 4U;
        if (clen > size - pos - 12U)
        {
            ok = lh_bool_false;
            break;
        }
        const lh_byte_t *cdata = data + pos + 8U;
        const lh_u32_t expected_crc = lh_draw_png_read_be32(cdata + clen);
        const lh_u32_t actual_crc = lh_hash_crc32_update(0U, ctype, clen + 4U);
        if (expected_crc != actual_crc)
        {
            ok = lh_bool_false;
            break;
        }

        if (lh_draw_png_tag_equals(ctype, 'P', 'L', 'T', 'E'))
        {
            if (clen % 3U != 0U)
            {
                ok = lh_bool_false;
                break;
            }
            palette = cdata;
            palette_len = clen / 3U;
        }
        else if (lh_draw_png_tag_equals(ctype, 't', 'R', 'N', 'S'))
        {
            trns = cdata;
            trns_len = clen;
        }
        else if (lh_draw_png_tag_equals(ctype, 'I', 'D', 'A', 'T'))
        {
            if (lh_null_eq(single_idat) && lh_array_is_empty(lh_addr_of(idat_buf)))
            {
                single_idat = cdata;
                single_idat_len = clen;
            }
            else
            {
                if (lh_null_ne(single_idat))
                {
                    lh_array_push_back_of(lh_addr_of(idat_buf), single_idat, single_idat_len);
                    single_idat = lh_null;
                }
                lh_array_push_back_of(lh_addr_of(idat_buf), cdata, clen);
            }
        }
        else if (lh_draw_png_tag_equals(ctype, 'I', 'E', 'N', 'D'))
        {
            seen_iend = lh_bool_true;
        }

        pos += 12U + clen;
    }

    if (ok && (!seen_iend || (color_type == 3U && lh_null_eq(palette))))
    {
        ok = lh_bool_false;
    }

    const lh_byte_t *zdata = lh_null_ne(single_idat)
                                 ? single_idat
                                 : lh_cast_static(const lh_byte_t *, lh_array_get_data(lh_addr_of(idat_buf)));
    const lh_usize_t zlen =
        lh_null_ne(single_idat) ? single_idat_len : lh_array_get_size(lh_addr_of(idat_buf));

    if (ok && zlen < 6U)
    {
        ok = lh_bool_false;
    }
    if (ok)
    {
        const lh_byte_t cmf = zdata[0];
        const lh_byte_t flg = zdata[1];
        const lh_u16_t check =
            lh_cast_static(lh_u16_t, lh_cast_static(lh_u16_t, cmf) * 256U + flg);
        if ((cmf & 0x0FU) != 8U || (cmf >> 4U) > 7U || (flg & 0x20U) != 0U || check % 31U != 0U)
        {
            ok = lh_bool_false;
        }
    }

    lh_byte_t *scan = lh_null;
    if (ok)
    {
        scan = lh_ptr_cast(lh_byte_t, lh_runtime_allocator_alloc(raw_bytes));
        lh_usize_t consumed = 0U;
        lh_usize_t written = 0U;
        ok = lh_compress_deflate_try_decode(zdata + 2U, zlen - 2U, scan, raw_bytes,
                                            lh_addr_of(consumed), lh_addr_of(written)) &&
             written == raw_bytes;
    }

    if (ok)
    {
        const lh_usize_t dst_row_stride = lh_cast_static(lh_usize_t, w) * 4U;
        const lh_byte_t *prev = lh_null;
        for (lh_u32_t y = 0U; y < h; ++y)
        {
            lh_byte_t *row_hdr = scan + lh_cast_static(lh_usize_t, y) * scan_stride;
            lh_byte_t *row = row_hdr + 1U;
            if (!lh_draw_png_try_unfilter_row(row_hdr[0], row, prev, row_bytes, bpp))
            {
                ok = lh_bool_false;
                break;
            }
            lh_draw_png_row_to_rgba(row, out_rgba + lh_cast_static(lh_usize_t, y) * dst_row_stride,
                                    w, color_type, palette, palette_len, trns, trns_len);
            prev = row;
        }
    }

    if (lh_null_ne(scan))
    {
        lh_runtime_allocator_free(scan);
    }
    lh_array_deinit(lh_addr_of(idat_buf));

    if (ok)
    {
        if (lh_null_ne(out_width))
        {
            *out_width = w;
        }
        if (lh_null_ne(out_height))
        {
            *out_height = h;
        }
    }
    return ok;
}
