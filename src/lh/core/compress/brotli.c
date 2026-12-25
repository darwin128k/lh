#include <lh/core/compress/brotli.h>

#include <lh/core/attribute/unused.h>
#include <lh/core/compress/brotli/dict.h>
#include <lh/core/compress/brotli/prefix.h>
#include <lh/core/memory/std.h>
#include <lh/core/null.h>
#include <lh/core/ptr.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/runtime/assert.h>
#include <lh/core/runtime/error/code.h>
#include <lh/core/util/return.h>

#define LH_COMPRESS_BROTLI_INLINE_TREES 12U

static const lh_s8_t lh_brotli_dist_ring_offset[16] = {0,  1, 2,  3, -1, 1, -2, 2,
                                                       -3, 3, -1, 1, -2, 2, -3, 3};

static const lh_u8_t lh_brotli_dist_ring_idx[16] = {0U, 1U, 2U, 3U, 0U, 0U, 0U, 0U,
                                                    0U, 0U, 1U, 1U, 1U, 1U, 1U, 1U};

lh_bool_t
lh_compress_brotli_try_decode(const lh_byte_t *input, lh_usize_t input_size, lh_byte_t *output,
                              lh_usize_t output_capacity, lh_usize_t *decoded_size)
{
    lh_return_if(lh_null_eq(decoded_size), lh_bool_false);
    *decoded_size = 0U;
    lh_return_if(lh_null_eq(input) || (output_capacity > 0U && lh_null_eq(output)), lh_bool_false);

    lh_compress_brotli_bits_t bits;
    lh_compress_brotli_bits_init(&bits, input, input_size);

    /* 1. Stream header: WBITS */
    lh_u32_t wbits = 16U;
    lh_u32_t w0 = 0U;
    lh_return_ifn(lh_compress_brotli_bits_read(&bits, 1U, &w0), lh_bool_false);
    if (w0 != 0U)
    {
        lh_u32_t wn = 0U;
        lh_return_ifn(lh_compress_brotli_bits_read(&bits, 3U, &wn), lh_bool_false);
        if (wn != 0U)
        {
            wbits = 17U + wn;
        }
        else
        {
            lh_u32_t wm = 0U;
            lh_return_ifn(lh_compress_brotli_bits_read(&bits, 3U, &wm), lh_bool_false);
            if (wm == 0U)
            {
                wbits = 17U;
            }
            else if (wm >= 2U)
            {
                wbits = 8U + wm;
            }
            else
            {
                return lh_bool_false;
            }
        }
    }

    const lh_usize_t window_max = (lh_cast_static(lh_usize_t, 1U) << wbits) - 16U;
    lh_u32_t dist_ring[4] = {16U, 15U, 11U, 4U};
    lh_u32_t ring_pos = 3U;
    lh_usize_t total_out = 0U;

    lh_compress_brotli_huff_t inline_trees[LH_COMPRESS_BROTLI_INLINE_TREES];

    /* 2. Meta-block loop */
    lh_u32_t is_last = 0U;
    while (is_last == 0U)
    {
        lh_return_ifn(lh_compress_brotli_bits_read(&bits, 1U, &is_last), lh_bool_false);
        if (is_last != 0U)
        {
            lh_u32_t is_empty = 0U;
            lh_return_ifn(lh_compress_brotli_bits_read(&bits, 1U, &is_empty), lh_bool_false);
            if (is_empty != 0U)
            {
                break;
            }
        }

        lh_u32_t mnibbles_code = 0U;
        lh_return_ifn(lh_compress_brotli_bits_read(&bits, 2U, &mnibbles_code), lh_bool_false);
        if (mnibbles_code == 3U)
        {
            /* Metadata meta-block */
            lh_u32_t reserved = 0U;
            lh_return_ifn(lh_compress_brotli_bits_read(&bits, 1U, &reserved), lh_bool_false);
            lh_return_if(reserved != 0U, lh_bool_false);
            lh_u32_t mskipbytes = 0U;
            lh_return_ifn(lh_compress_brotli_bits_read(&bits, 2U, &mskipbytes), lh_bool_false);
            if (mskipbytes > 0U)
            {
                lh_u32_t skiplen = 0U;
                lh_return_ifn(lh_compress_brotli_bits_read(&bits, mskipbytes * 8U, &skiplen),
                              lh_bool_false);
                ++skiplen;
                lh_return_ifn(lh_compress_brotli_bits_align_zero(&bits), lh_bool_false);
                for (lh_u32_t s = 0U; s < skiplen; ++s)
                {
                    lh_byte_t dummy = 0U;
                    lh_return_ifn(lh_compress_brotli_bits_read_aligned_bytes(&bits, &dummy, 1U),
                                  lh_bool_false);
                }
            }
            else
            {
                lh_return_ifn(lh_compress_brotli_bits_align_zero(&bits), lh_bool_false);
            }
            continue;
        }

        const lh_u32_t mnibbles = mnibbles_code + 4U;
        lh_u32_t mlen_minus_1 = 0U;
        lh_return_ifn(lh_compress_brotli_bits_read(&bits, mnibbles * 4U, &mlen_minus_1),
                      lh_bool_false);
        if (mnibbles > 4U && (mlen_minus_1 >> ((mnibbles - 1U) * 4U)) == 0U)
        {
            return lh_bool_false;
        }
        const lh_usize_t mlen = lh_cast_static(lh_usize_t, mlen_minus_1) + 1U;
        lh_return_if(total_out + mlen > output_capacity, lh_bool_false);

        if (is_last == 0U)
        {
            lh_u32_t is_uncompressed = 0U;
            lh_return_ifn(lh_compress_brotli_bits_read(&bits, 1U, &is_uncompressed), lh_bool_false);
            if (is_uncompressed != 0U)
            {
                lh_return_ifn(lh_compress_brotli_bits_align_zero(&bits), lh_bool_false);
                lh_return_ifn(
                    lh_compress_brotli_bits_read_aligned_bytes(&bits, output + total_out, mlen),
                    lh_bool_false);
                total_out += mlen;
                continue;
            }
        }

        /* Compressed meta-block */
        lh_u32_t nbltypes[3] = {1U, 1U, 1U};
        lh_compress_brotli_huff_t btype_trees[3];
        lh_compress_brotli_huff_t blen_trees[3];
        lh_u32_t blen_rem[3] = {1U << 28, 1U << 28, 1U << 28};
        lh_u32_t btype_cur[3] = {0U, 0U, 0U};
        lh_u32_t btype_prev[3] = {1U, 1U, 1U};

        for (lh_u32_t cat = 0U; cat < 3U; ++cat)
        {
            lh_return_ifn(lh_compress_brotli_read_varlen(&bits, &nbltypes[cat]), lh_bool_false);
            lh_return_if(nbltypes[cat] > 256U, lh_bool_false);
            if (nbltypes[cat] >= 2U)
            {
                lh_return_ifn(
                    lh_compress_brotli_huff_read_tree(&btype_trees[cat], &bits, nbltypes[cat] + 2U),
                    lh_bool_false);
                lh_return_ifn(lh_compress_brotli_huff_read_tree(&blen_trees[cat], &bits, 26U),
                              lh_bool_false);
                lh_return_ifn(
                    lh_compress_brotli_read_block_len(&blen_trees[cat], &bits, &blen_rem[cat]),
                    lh_bool_false);
            }
        }

        lh_u32_t npostfix = 0U;
        lh_u32_t ndirect_bits = 0U;
        lh_return_ifn(lh_compress_brotli_bits_read(&bits, 2U, &npostfix), lh_bool_false);
        lh_return_ifn(lh_compress_brotli_bits_read(&bits, 4U, &ndirect_bits), lh_bool_false);
        const lh_u32_t ndirect = ndirect_bits << npostfix;

        lh_u8_t ctx_modes[256];
        for (lh_u32_t i = 0U; i < nbltypes[0]; ++i)
        {
            lh_u32_t m = 0U;
            lh_return_ifn(lh_compress_brotli_bits_read(&bits, 2U, &m), lh_bool_false);
            ctx_modes[i] = lh_cast_static(lh_u8_t, m);
        }

        lh_u32_t ntrees_l = 1U;
        lh_u32_t ntrees_d = 1U;
        lh_return_ifn(lh_compress_brotli_read_varlen(&bits, &ntrees_l), lh_bool_false);
        lh_return_if(ntrees_l > 256U, lh_bool_false);

        lh_u8_t inline_cmap_l[64U * 4U];
        lh_u8_t inline_cmap_d[4U * 4U];
        lh_u8_t *cmap_l = inline_cmap_l;
        lh_u8_t *cmap_d = inline_cmap_d;
        lh_bool_t heap_cmap_l = lh_bool_false;
        lh_bool_t heap_cmap_d = lh_bool_false;

        const lh_usize_t cmap_l_sz = lh_cast_static(lh_usize_t, nbltypes[0]) * 64U;
        if (cmap_l_sz > sizeof(inline_cmap_l))
        {
            cmap_l = lh_ptr_rcast(lh_u8_t, lh_runtime_allocator_try_alloc_zero(1U, cmap_l_sz));
            lh_return_if(lh_null_eq(cmap_l), lh_bool_false);
            heap_cmap_l = lh_bool_true;
        }

        if (!lh_compress_brotli_read_context_map(&bits, lh_cast_static(lh_u32_t, cmap_l_sz),
                                                 ntrees_l, cmap_l))
        {
            if (heap_cmap_l)
            {
                LH_ATTRIBUTE_UNUSED(lh_runtime_allocator_try_free(cmap_l));
            }
            return lh_bool_false;
        }

        if (!lh_compress_brotli_read_varlen(&bits, &ntrees_d) || ntrees_d > 256U)
        {
            if (heap_cmap_l)
            {
                LH_ATTRIBUTE_UNUSED(lh_runtime_allocator_try_free(cmap_l));
            }
            return lh_bool_false;
        }

        const lh_usize_t cmap_d_sz = lh_cast_static(lh_usize_t, nbltypes[2]) * 4U;
        if (cmap_d_sz > sizeof(inline_cmap_d))
        {
            cmap_d = lh_ptr_rcast(lh_u8_t, lh_runtime_allocator_try_alloc_zero(1U, cmap_d_sz));
            if (lh_null_eq(cmap_d))
            {
                if (heap_cmap_l)
                {
                    LH_ATTRIBUTE_UNUSED(lh_runtime_allocator_try_free(cmap_l));
                }
                return lh_bool_false;
            }
            heap_cmap_d = lh_bool_true;
        }

        if (!lh_compress_brotli_read_context_map(&bits, lh_cast_static(lh_u32_t, cmap_d_sz),
                                                 ntrees_d, cmap_d))
        {
            if (heap_cmap_l)
            {
                LH_ATTRIBUTE_UNUSED(lh_runtime_allocator_try_free(cmap_l));
            }
            if (heap_cmap_d)
            {
                LH_ATTRIBUTE_UNUSED(lh_runtime_allocator_try_free(cmap_d));
            }
            return lh_bool_false;
        }

        const lh_usize_t total_trees = lh_cast_static(lh_usize_t, ntrees_l) +
                                       lh_cast_static(lh_usize_t, nbltypes[1]) +
                                       lh_cast_static(lh_usize_t, ntrees_d);
        lh_compress_brotli_huff_t *trees_buf = inline_trees;
        lh_bool_t heap_trees = lh_bool_false;
        if (total_trees > LH_COMPRESS_BROTLI_INLINE_TREES)
        {
            trees_buf = lh_ptr_rcast(lh_compress_brotli_huff_t,
                                     lh_runtime_allocator_try_alloc_zero(
                                         total_trees, sizeof(lh_compress_brotli_huff_t)));
            if (lh_null_eq(trees_buf))
            {
                if (heap_cmap_l)
                {
                    LH_ATTRIBUTE_UNUSED(lh_runtime_allocator_try_free(cmap_l));
                }
                if (heap_cmap_d)
                {
                    LH_ATTRIBUTE_UNUSED(lh_runtime_allocator_try_free(cmap_d));
                }
                return lh_bool_false;
            }
            heap_trees = lh_bool_true;
        }

        lh_compress_brotli_huff_t *trees_l = trees_buf;
        lh_compress_brotli_huff_t *trees_i = trees_l + ntrees_l;
        lh_compress_brotli_huff_t *trees_d = trees_i + nbltypes[1];

        lh_bool_t ok = lh_bool_true;
        for (lh_u32_t i = 0U; ok && i < ntrees_l; ++i)
        {
            ok = lh_compress_brotli_huff_read_tree(&trees_l[i], &bits, 256U);
        }
        for (lh_u32_t i = 0U; ok && i < nbltypes[1]; ++i)
        {
            ok = lh_compress_brotli_huff_read_tree(&trees_i[i], &bits, 704U);
        }
        const lh_u32_t dist_alpha = 16U + ndirect + (48U << npostfix);
        for (lh_u32_t i = 0U; ok && i < ntrees_d; ++i)
        {
            ok = lh_compress_brotli_huff_read_tree(&trees_d[i], &bits, dist_alpha);
        }

        lh_usize_t meta_written = 0U;
        while (ok && meta_written < mlen)
        {
            if (blen_rem[1] == 0U)
            {
                lh_u16_t bt = 0U;
                if (!lh_compress_brotli_huff_read_sym(&btype_trees[1], &bits, &bt))
                {
                    ok = lh_bool_false;
                    break;
                }
                lh_u32_t next_bt = bt;
                if (bt == 0U)
                {
                    next_bt = btype_prev[1];
                }
                else if (bt == 1U)
                {
                    next_bt = (btype_cur[1] + 1U) % nbltypes[1];
                }
                else
                {
                    next_bt = bt - 2U;
                }
                btype_prev[1] = btype_cur[1];
                btype_cur[1] = next_bt;
                if (!lh_compress_brotli_read_block_len(&blen_trees[1], &bits, &blen_rem[1]))
                {
                    ok = lh_bool_false;
                    break;
                }
            }
            --blen_rem[1];

            lh_u16_t iac = 0U;
            lh_u32_t ins_len = 0U;
            lh_u32_t copy_len = 0U;
            lh_bool_t dist_zero = lh_bool_false;
            if (!lh_compress_brotli_huff_read_sym(&trees_i[btype_cur[1]], &bits, &iac) ||
                !lh_compress_brotli_decode_iac(iac, &bits, &ins_len, &copy_len, &dist_zero))
            {
                ok = lh_bool_false;
                break;
            }

            if (meta_written + ins_len > mlen)
            {
                ok = lh_bool_false;
                break;
            }

            for (lh_u32_t k = 0U; k < ins_len; ++k)
            {
                if (blen_rem[0] == 0U)
                {
                    lh_u16_t bt = 0U;
                    if (!lh_compress_brotli_huff_read_sym(&btype_trees[0], &bits, &bt))
                    {
                        ok = lh_bool_false;
                        break;
                    }
                    lh_u32_t next_bt = bt;
                    if (bt == 0U)
                    {
                        next_bt = btype_prev[0];
                    }
                    else if (bt == 1U)
                    {
                        next_bt = (btype_cur[0] + 1U) % nbltypes[0];
                    }
                    else
                    {
                        next_bt = bt - 2U;
                    }
                    btype_prev[0] = btype_cur[0];
                    btype_cur[0] = next_bt;
                    if (!lh_compress_brotli_read_block_len(&blen_trees[0], &bits, &blen_rem[0]))
                    {
                        ok = lh_bool_false;
                        break;
                    }
                }
                --blen_rem[0];

                const lh_byte_t p1 = (total_out >= 1U) ? output[total_out - 1U] : 0U;
                const lh_byte_t p2 = (total_out >= 2U) ? output[total_out - 2U] : 0U;
                const lh_u8_t ctx =
                    lh_compress_brotli_context_lookup(ctx_modes[btype_cur[0]], p1, p2);
                const lh_u8_t tid = cmap_l[btype_cur[0] * 64U + ctx];
                lh_u16_t lit = 0U;
                if (!lh_compress_brotli_huff_read_sym(&trees_l[tid], &bits, &lit))
                {
                    ok = lh_bool_false;
                    break;
                }
                output[total_out++] = lh_cast_static(lh_byte_t, lit);
                ++meta_written;
            }

            if (!ok || meta_written >= mlen)
            {
                break;
            }

            lh_u32_t dist = 0U;
            if (dist_zero)
            {
                dist = dist_ring[ring_pos & 3U];
            }
            else
            {
                if (blen_rem[2] == 0U)
                {
                    lh_u16_t bt = 0U;
                    if (!lh_compress_brotli_huff_read_sym(&btype_trees[2], &bits, &bt))
                    {
                        ok = lh_bool_false;
                        break;
                    }
                    lh_u32_t next_bt = bt;
                    if (bt == 0U)
                    {
                        next_bt = btype_prev[2];
                    }
                    else if (bt == 1U)
                    {
                        next_bt = (btype_cur[2] + 1U) % nbltypes[2];
                    }
                    else
                    {
                        next_bt = bt - 2U;
                    }
                    btype_prev[2] = btype_cur[2];
                    btype_cur[2] = next_bt;
                    if (!lh_compress_brotli_read_block_len(&blen_trees[2], &bits, &blen_rem[2]))
                    {
                        ok = lh_bool_false;
                        break;
                    }
                }
                --blen_rem[2];

                const lh_u32_t dctx = (copy_len >= 5U) ? 3U : (copy_len - 2U);
                const lh_u8_t dtid = cmap_d[btype_cur[2] * 4U + dctx];
                lh_u16_t dcode = 0U;
                if (!lh_compress_brotli_huff_read_sym(&trees_d[dtid], &bits, &dcode))
                {
                    ok = lh_bool_false;
                    break;
                }

                lh_bool_t push_ring = lh_bool_true;
                if (dcode < 16U)
                {
                    const lh_u32_t base_d =
                        dist_ring[(ring_pos - lh_brotli_dist_ring_idx[dcode]) & 3U];
                    const lh_s32_t val =
                        lh_cast_static(lh_s32_t, base_d) +
                        lh_cast_static(lh_s32_t, lh_brotli_dist_ring_offset[dcode]);
                    if (val <= 0)
                    {
                        ok = lh_bool_false;
                        break;
                    }
                    dist = lh_cast_static(lh_u32_t, val);
                    if (dcode == 0U)
                    {
                        push_ring = lh_bool_false;
                    }
                }
                else if (dcode < 16U + ndirect)
                {
                    dist = dcode - 15U;
                }
                else
                {
                    const lh_u32_t adj = dcode - (16U + ndirect);
                    const lh_u32_t hcode = adj >> npostfix;
                    const lh_u32_t lcode = adj & ((1U << npostfix) - 1U);
                    const lh_u32_t nbits = 1U + (hcode >> 1U);
                    const lh_u32_t offset = ((2U + (hcode & 1U)) << nbits) - 4U;
                    lh_u32_t extra = 0U;
                    if (!lh_compress_brotli_bits_read(&bits, nbits, &extra))
                    {
                        ok = lh_bool_false;
                        break;
                    }
                    dist = ((offset + extra) << npostfix) + lcode + ndirect + 1U;
                }

                const lh_usize_t max_bwd = (total_out < window_max) ? total_out : window_max;
                if (push_ring && dist <= max_bwd)
                {
                    ++ring_pos;
                    dist_ring[ring_pos & 3U] = dist;
                }
            }

            const lh_usize_t max_bwd = (total_out < window_max) ? total_out : window_max;
            if (dist <= max_bwd)
            {
                if (dist == 0U || meta_written + copy_len > mlen)
                {
                    ok = lh_bool_false;
                    break;
                }
                if (dist >= copy_len && copy_len >= 8U)
                {
                    lh_memory_std_copy(output + total_out, output + total_out - dist, copy_len);
                    total_out += copy_len;
                }
                else
                {
                    for (lh_u32_t k = 0U; k < copy_len; ++k)
                    {
                        output[total_out] = output[total_out - dist];
                        ++total_out;
                    }
                }
                meta_written += copy_len;
            }
            else
            {
                const lh_usize_t dict_idx_full = lh_cast_static(lh_usize_t, dist) - max_bwd - 1U;
                const lh_u8_t dbits = lh_compress_brotli_dict_get_size_bits(copy_len);
                if (dbits == 0U)
                {
                    ok = lh_bool_false;
                    break;
                }
                const lh_usize_t widx =
                    dict_idx_full & ((lh_cast_static(lh_usize_t, 1U) << dbits) - 1U);
                const lh_usize_t tid = dict_idx_full >> dbits;
                lh_byte_t word_buf[48];
                lh_usize_t word_out_len = 0U;
                if (!lh_compress_brotli_dict_apply_transform(copy_len, widx, tid, word_buf,
                                                             sizeof(word_buf), &word_out_len) ||
                    meta_written + word_out_len > mlen)
                {
                    ok = lh_bool_false;
                    break;
                }
                for (lh_usize_t k = 0U; k < word_out_len; ++k)
                {
                    output[total_out++] = word_buf[k];
                }
                meta_written += word_out_len;
            }
        }

        if (heap_trees)
        {
            LH_ATTRIBUTE_UNUSED(lh_runtime_allocator_try_free(trees_buf));
        }
        if (heap_cmap_l)
        {
            LH_ATTRIBUTE_UNUSED(lh_runtime_allocator_try_free(cmap_l));
        }
        if (heap_cmap_d)
        {
            LH_ATTRIBUTE_UNUSED(lh_runtime_allocator_try_free(cmap_d));
        }
        if (!ok)
        {
            return lh_bool_false;
        }
    }

    lh_return_ifn(lh_compress_brotli_bits_align_zero(&bits), lh_bool_false);
    *decoded_size = total_out;
    return lh_bool_true;
}

lh_void
lh_compress_brotli_decode(const lh_byte_t *input, lh_usize_t input_size, lh_byte_t *output,
                          lh_usize_t output_capacity, lh_usize_t *decoded_size)
{
    lh_runtime_check_ifn(
        lh_compress_brotli_try_decode(input, input_size, output, output_capacity, decoded_size),
        lh_runtime_error_code_invalid_argument);
}
