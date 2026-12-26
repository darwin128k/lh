/**
 * @file jpeg.c
 * @brief Implementation of `lh/core/draw/jpeg.h`.
 */

#include <lh/core/draw/jpeg.h>

#include <lh/core/bit/endian.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/image.h>
#include <lh/core/math/idct8x8.h>
#include <lh/core/memory/std.h>
#include <lh/core/util/return.h>

static const lh_byte_t m_jpeg_zigzag[64] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

lh_bool_t
lh_draw_jpeg_try_probe(const lh_byte_t *data, lh_usize_t size, lh_u32_t *out_width,
                       lh_u32_t *out_height)
{
    lh_return_if(lh_null_eq(data) || size < 4U, lh_bool_false);
    lh_return_if(data[0] != 0xFFU || data[1] != 0xD8U, lh_bool_false);

    lh_usize_t pos = 2U;
    while (pos + 1U < size)
    {
        if (data[pos] != 0xFFU)
        {
            return lh_bool_false;
        }
        while (pos < size && data[pos] == 0xFFU)
        {
            ++pos;
        }
        lh_return_if(pos >= size, lh_bool_false);
        const lh_byte_t marker = data[pos++];

        if (marker == 0xD9U || marker == 0xDAU)
        {
            return lh_bool_false;
        }
        if (marker == 0x00U || (marker >= 0xD0U && marker <= 0xD7U))
        {
            continue;
        }

        lh_return_if(pos + 2U > size, lh_bool_false);
        const lh_u16_t seg_len = lh_bit_unpack_be16(data + pos);
        lh_return_if(seg_len < 2U || pos + seg_len > size, lh_bool_false);

        if (marker == 0xC0U)
        {
            lh_return_if(seg_len < 11U, lh_bool_false);
            const lh_byte_t *p = data + pos + 2U;
            const lh_byte_t precision = p[0];
            const lh_u16_t h = lh_bit_unpack_be16(p + 1U);
            const lh_u16_t w = lh_bit_unpack_be16(p + 3U);
            const lh_byte_t ncomp = p[5];
            lh_return_if(precision != 8U || w == 0U || h == 0U || (ncomp != 1U && ncomp != 3U),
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

        pos += seg_len;
    }
    return lh_bool_false;
}

lh_bool_t
lh_draw_jpeg_decode_block(lh_draw_jpeg_bits_t *bits, const lh_draw_jpeg_huffman_t *dc_tbl,
                          const lh_draw_jpeg_huffman_t *ac_tbl, const lh_u16_t quant[64],
                          lh_s32_t *dc_pred, lh_byte_t *out, lh_usize_t out_stride)
{
    lh_s32_t coef[64];
    lh_memory_std_set(coef, 0, sizeof(coef));

    lh_byte_t dc_sym = 0U;
    lh_return_ifn(lh_draw_jpeg_bits_try_decode_huffman(bits, dc_tbl, lh_addr_of(dc_sym)),
                  lh_bool_false);
    lh_return_if(dc_sym > 11U, lh_bool_false);

    lh_s32_t dc_diff = 0;
    lh_return_ifn(lh_draw_jpeg_bits_try_read_signed(bits, dc_sym, lh_addr_of(dc_diff)),
                  lh_bool_false);
    *dc_pred += dc_diff;
    coef[0] = (*dc_pred) * lh_cast_static(lh_s32_t, quant[0]);

    lh_usize_t k = 1U;
    while (k < 64U)
    {
        lh_byte_t ac_sym = 0U;
        lh_return_ifn(lh_draw_jpeg_bits_try_decode_huffman(bits, ac_tbl, lh_addr_of(ac_sym)),
                      lh_bool_false);
        if (ac_sym == 0x00U)
        {
            break;
        }
        if (ac_sym == 0xF0U)
        {
            k += 16U;
            continue;
        }
        const lh_usize_t run = lh_cast_static(lh_usize_t, ac_sym >> 4U);
        const lh_u8_t sbits = ac_sym & 0x0FU;
        lh_return_if(sbits > 10U || k + run >= 64U, lh_bool_false);
        k += run;
        lh_s32_t ac_val = 0;
        lh_return_ifn(lh_draw_jpeg_bits_try_read_signed(bits, sbits, lh_addr_of(ac_val)),
                      lh_bool_false);
        coef[m_jpeg_zigzag[k]] = ac_val * lh_cast_static(lh_s32_t, quant[k]);
        ++k;
    }

    lh_math_idct8x8(coef, out, out_stride);
    return lh_bool_true;
}

lh_bool_t
lh_draw_jpeg_try_decode(const lh_byte_t *data, lh_usize_t size, lh_byte_t *out_rgba,
                        lh_usize_t out_capacity, lh_u32_t *out_width, lh_u32_t *out_height)
{
    lh_return_if(lh_null_eq(data) || lh_null_eq(out_rgba) || size < 4U, lh_bool_false);
    lh_return_if(data[0] != 0xFFU || data[1] != 0xD8U, lh_bool_false);

    lh_u16_t quant[4][64];
    lh_bool_t quant_valid[4] = {lh_bool_false, lh_bool_false, lh_bool_false, lh_bool_false};
    lh_draw_jpeg_huffman_t dc_huff[4];
    lh_draw_jpeg_huffman_t ac_huff[4];
    lh_memory_std_set(dc_huff, 0, sizeof(dc_huff));
    lh_memory_std_set(ac_huff, 0, sizeof(ac_huff));

    lh_u16_t width = 0U;
    lh_u16_t height = 0U;
    lh_byte_t ncomp = 0U;
    lh_byte_t comp_id[3] = {0U, 0U, 0U};
    lh_byte_t comp_h[3] = {1U, 1U, 1U};
    lh_byte_t comp_v[3] = {1U, 1U, 1U};
    lh_byte_t comp_q[3] = {0U, 0U, 0U};
    lh_byte_t comp_dc[3] = {0U, 0U, 0U};
    lh_byte_t comp_ac[3] = {0U, 0U, 0U};
    lh_u16_t restart_interval = 0U;
    lh_bool_t seen_sof0 = lh_bool_false;
    lh_bool_t seen_sos = lh_bool_false;
    lh_usize_t sos_data_pos = 0U;

    lh_usize_t pos = 2U;
    while (pos + 1U < size && !seen_sos)
    {
        lh_return_if(data[pos] != 0xFFU, lh_bool_false);
        while (pos < size && data[pos] == 0xFFU)
        {
            ++pos;
        }
        lh_return_if(pos >= size, lh_bool_false);
        const lh_byte_t marker = data[pos++];
        if (marker == 0x00U || (marker >= 0xD0U && marker <= 0xD7U))
        {
            continue;
        }
        lh_return_if(marker == 0xD9U || pos + 2U > size, lh_bool_false);
        const lh_u16_t seg_len = lh_bit_unpack_be16(data + pos);
        lh_return_if(seg_len < 2U || pos + seg_len > size, lh_bool_false);
        const lh_byte_t *seg = data + pos + 2U;
        const lh_usize_t seg_bytes = seg_len - 2U;

        if (marker == 0xDBU)
        {
            lh_usize_t off = 0U;
            while (off < seg_bytes)
            {
                const lh_byte_t pq_tq = seg[off++];
                const lh_byte_t pq = pq_tq >> 4U;
                const lh_byte_t tq = pq_tq & 0x0FU;
                lh_return_if(tq >= 4U || (pq != 0U && pq != 1U), lh_bool_false);
                const lh_usize_t entry_bytes = pq == 0U ? 64U : 128U;
                lh_return_if(off + entry_bytes > seg_bytes, lh_bool_false);
                for (lh_usize_t i = 0U; i < 64U; ++i)
                {
                    quant[tq][i] = pq == 0U ? seg[off + i] : lh_bit_unpack_be16(seg + off + i * 2U);
                }
                quant_valid[tq] = lh_bool_true;
                off += entry_bytes;
            }
        }
        else if (marker == 0xC4U)
        {
            lh_usize_t off = 0U;
            while (off < seg_bytes)
            {
                lh_return_if(off + 17U > seg_bytes, lh_bool_false);
                const lh_byte_t tc_th = seg[off++];
                const lh_byte_t tc = tc_th >> 4U;
                const lh_byte_t th = tc_th & 0x0FU;
                lh_return_if(tc > 1U || th >= 4U, lh_bool_false);
                const lh_byte_t *counts = seg + off;
                off += 16U;
                lh_usize_t syms = 0U;
                for (lh_usize_t i = 0U; i < 16U; ++i)
                {
                    syms += counts[i];
                }
                lh_return_if(off + syms > seg_bytes, lh_bool_false);
                lh_draw_jpeg_huffman_t *tbl = tc == 0U ? &dc_huff[th] : &ac_huff[th];
                lh_return_ifn(lh_draw_jpeg_huffman_try_build(tbl, counts, seg + off, syms),
                              lh_bool_false);
                off += syms;
            }
        }
        else if (marker == 0xDDU)
        {
            lh_return_if(seg_bytes != 2U, lh_bool_false);
            restart_interval = lh_bit_unpack_be16(seg);
        }
        else if (marker == 0xC0U)
        {
            lh_return_if(seg_bytes < 6U, lh_bool_false);
            const lh_byte_t precision = seg[0];
            height = lh_bit_unpack_be16(seg + 1U);
            width = lh_bit_unpack_be16(seg + 3U);
            ncomp = seg[5];
            lh_return_if(precision != 8U || width == 0U || height == 0U ||
                             (ncomp != 1U && ncomp != 3U) || seg_bytes != 6U + ncomp * 3U,
                         lh_bool_false);
            for (lh_usize_t c = 0U; c < ncomp; ++c)
            {
                comp_id[c] = seg[6U + c * 3U];
                const lh_byte_t hv = seg[7U + c * 3U];
                comp_h[c] = hv >> 4U;
                comp_v[c] = hv & 0x0FU;
                comp_q[c] = seg[8U + c * 3U];
                lh_return_if(comp_h[c] == 0U || comp_h[c] > 2U || comp_v[c] == 0U ||
                                 comp_v[c] > 2U || comp_q[c] >= 4U,
                             lh_bool_false);
            }
            seen_sof0 = lh_bool_true;
        }
        else if (marker == 0xDAU)
        {
            lh_return_if(!seen_sof0 || seg_bytes < 1U + ncomp * 2U + 3U, lh_bool_false);
            const lh_byte_t ns = seg[0];
            lh_return_if(ns != ncomp, lh_bool_false);
            for (lh_usize_t s = 0U; s < ns; ++s)
            {
                const lh_byte_t cid = seg[1U + s * 2U];
                const lh_byte_t td_ta = seg[2U + s * 2U];
                lh_bool_t matched = lh_bool_false;
                for (lh_usize_t c = 0U; c < ncomp; ++c)
                {
                    if (comp_id[c] == cid)
                    {
                        comp_dc[c] = td_ta >> 4U;
                        comp_ac[c] = td_ta & 0x0FU;
                        lh_return_if(comp_dc[c] >= 4U || comp_ac[c] >= 4U, lh_bool_false);
                        matched = lh_bool_true;
                        break;
                    }
                }
                lh_return_ifn(matched, lh_bool_false);
            }
            seen_sos = lh_bool_true;
            sos_data_pos = pos + seg_len;
        }

        pos += seg_len;
    }

    lh_return_if(!seen_sof0 || !seen_sos, lh_bool_false);
    lh_usize_t out_bytes = 0U;
    lh_return_ifn(lh_draw_image_try_byte_size(width, height, lh_addr_of(out_bytes)), lh_bool_false);
    lh_return_if(out_capacity < out_bytes, lh_bool_false);

    for (lh_usize_t c = 0U; c < ncomp; ++c)
    {
        lh_return_if(!quant_valid[comp_q[c]] || !lh_draw_jpeg_huffman_is_valid(&dc_huff[comp_dc[c]]) ||
                         !lh_draw_jpeg_huffman_is_valid(&ac_huff[comp_ac[c]]),
                     lh_bool_false);
    }

    lh_byte_t max_h = 1U;
    lh_byte_t max_v = 1U;
    for (lh_usize_t c = 0U; c < ncomp; ++c)
    {
        if (comp_h[c] > max_h)
        {
            max_h = comp_h[c];
        }
        if (comp_v[c] > max_v)
        {
            max_v = comp_v[c];
        }
    }

    const lh_usize_t mcu_w = lh_cast_static(lh_usize_t, max_h) * 8U;
    const lh_usize_t mcu_h = lh_cast_static(lh_usize_t, max_v) * 8U;
    const lh_usize_t mcus_x = (width + mcu_w - 1U) / mcu_w;
    const lh_usize_t mcus_y = (height + mcu_h - 1U) / mcu_h;

    lh_draw_jpeg_bits_t bits;
    lh_draw_jpeg_bits_init(lh_addr_of(bits), data + sos_data_pos, size - sos_data_pos);

    lh_s32_t dc_pred[3] = {0, 0, 0};
    lh_byte_t mcu_buf[3][16 * 16];
    lh_u32_t mcu_count = 0U;

    for (lh_usize_t my = 0U; my < mcus_y; ++my)
    {
        for (lh_usize_t mx = 0U; mx < mcus_x; ++mx)
        {
            if (restart_interval != 0U && mcu_count > 0U && (mcu_count % restart_interval) == 0U)
            {
                lh_return_ifn(lh_draw_jpeg_bits_try_restart(lh_addr_of(bits)), lh_bool_false);
                dc_pred[0] = 0;
                dc_pred[1] = 0;
                dc_pred[2] = 0;
            }

            for (lh_usize_t c = 0U; c < ncomp; ++c)
            {
                const lh_usize_t stride = lh_cast_static(lh_usize_t, comp_h[c]) * 8U;
                for (lh_usize_t bv = 0U; bv < comp_v[c]; ++bv)
                {
                    for (lh_usize_t bh = 0U; bh < comp_h[c]; ++bh)
                    {
                        lh_byte_t *dst = mcu_buf[c] + (bv * 8U) * stride + bh * 8U;
                        lh_return_ifn(lh_draw_jpeg_decode_block(
                                          lh_addr_of(bits), &dc_huff[comp_dc[c]],
                                          &ac_huff[comp_ac[c]], quant[comp_q[c]],
                                          lh_addr_of(dc_pred[c]), dst, stride),
                                      lh_bool_false);
                    }
                }
            }

            const lh_usize_t px0 = mx * mcu_w;
            const lh_usize_t py0 = my * mcu_h;
            const lh_usize_t cw = px0 + mcu_w <= width ? mcu_w : (width - px0);
            const lh_usize_t ch = py0 + mcu_h <= height ? mcu_h : (height - py0);

            for (lh_usize_t y = 0U; y < ch; ++y)
            {
                lh_byte_t *row_out =
                    out_rgba + ((py0 + y) * lh_cast_static(lh_usize_t, width) + px0) * 4U;
                if (ncomp == 1U)
                {
                    const lh_byte_t *y_row = mcu_buf[0] + y * mcu_w;
                    for (lh_usize_t x = 0U; x < cw; ++x)
                    {
                        const lh_byte_t g = y_row[x];
                        row_out[0] = g;
                        row_out[1] = g;
                        row_out[2] = g;
                        row_out[3] = 0xFFU;
                        row_out += 4U;
                    }
                }
                else
                {
                    const lh_usize_t y_stride = lh_cast_static(lh_usize_t, comp_h[0]) * 8U;
                    const lh_usize_t cb_stride = lh_cast_static(lh_usize_t, comp_h[1]) * 8U;
                    const lh_usize_t cr_stride = lh_cast_static(lh_usize_t, comp_h[2]) * 8U;
                    const lh_usize_t y_sx = max_h / comp_h[0];
                    const lh_usize_t y_sy = max_v / comp_v[0];
                    const lh_usize_t cb_sx = max_h / comp_h[1];
                    const lh_usize_t cb_sy = max_v / comp_v[1];
                    const lh_usize_t cr_sx = max_h / comp_h[2];
                    const lh_usize_t cr_sy = max_v / comp_v[2];

                    for (lh_usize_t x = 0U; x < cw; ++x)
                    {
                        const lh_byte_t yv = mcu_buf[0][(y / y_sy) * y_stride + (x / y_sx)];
                        const lh_byte_t cb = mcu_buf[1][(y / cb_sy) * cb_stride + (x / cb_sx)];
                        const lh_byte_t cr = mcu_buf[2][(y / cr_sy) * cr_stride + (x / cr_sx)];
                        lh_draw_color_pack(lh_draw_color_from_ycbcr(yv, cb, cr), row_out);
                        row_out += 4U;
                    }
                }
            }

            ++mcu_count;
        }
    }

    if (lh_null_ne(out_width))
    {
        *out_width = width;
    }
    if (lh_null_ne(out_height))
    {
        *out_height = height;
    }
    return lh_bool_true;
}
