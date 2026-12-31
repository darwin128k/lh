#include <lh/core/compress/brotli/prefix.h>

#include <lh/core/null.h>
#include <lh/core/util/return.h>

static const lh_u8_t lh_brotli_cl_order[18] = {1U, 2U, 3U, 4U,  0U,  5U,  17U, 6U,  16U,
                                               7U, 8U, 9U, 10U, 11U, 12U, 13U, 14U, 15U};

static const lh_u32_t lh_brotli_ins_base[24] = {
    0U,  1U,  2U,  3U,  4U,   5U,   6U,   8U,   10U,   14U,   18U,   26U,
    34U, 50U, 66U, 98U, 130U, 194U, 322U, 578U, 1090U, 2114U, 6210U, 22594U};

static const lh_u8_t lh_brotli_ins_extra[24] = {0U, 0U, 0U, 0U, 0U, 0U, 1U, 1U, 2U,  2U,  3U,  3U,
                                                4U, 4U, 5U, 5U, 6U, 7U, 8U, 9U, 10U, 12U, 14U, 24U};

static const lh_u32_t lh_brotli_copy_base[24] = {2U,  3U,   4U,   5U,   6U,   7U,   8U,    9U,
                                                 10U, 12U,  14U,  18U,  22U,  30U,  38U,   54U,
                                                 70U, 102U, 134U, 198U, 326U, 582U, 1094U, 2118U};

static const lh_u8_t lh_brotli_copy_extra[24] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 1U, 1U, 2U,  2U,
                                                 3U, 3U, 4U, 4U, 5U, 5U, 6U, 7U, 8U, 9U, 10U, 24U};

static const lh_u8_t lh_brotli_iac_ins_lut[11] = {0U, 0U, 0U, 0U, 8U, 8U, 0U, 16U, 8U, 16U, 16U};
static const lh_u8_t lh_brotli_iac_copy_lut[11] = {0U, 8U, 0U, 8U, 0U, 8U, 16U, 0U, 16U, 8U, 16U};

static const lh_u32_t lh_brotli_blen_base[26] = {
    1U,   5U,   9U,   13U,  17U,  25U,  33U,  41U,  49U,   65U,   81U,   97U,   113U,
    145U, 177U, 209U, 241U, 305U, 369U, 497U, 753U, 1265U, 2289U, 4337U, 8433U, 16625U};

static const lh_u8_t lh_brotli_blen_extra[26] = {2U, 2U, 2U, 2U,  3U,  3U,  3U,  3U, 4U,
                                                 4U, 4U, 4U, 5U,  5U,  5U,  5U,  6U, 6U,
                                                 7U, 8U, 9U, 10U, 11U, 12U, 13U, 24U};

lh_void
lh_compress_brotli_bits_init(lh_compress_brotli_bits_t *self, const lh_byte_t *data,
                             lh_usize_t size)
{
    self->data = data;
    self->size = size;
    self->byte_pos = 0U;
    self->bit_buf = 0U;
    self->bit_count = 0U;
}

lh_bool_t
lh_compress_brotli_bits_fill(lh_compress_brotli_bits_t *self, lh_u32_t nbits)
{
    while (self->bit_count < nbits)
    {
        if (self->byte_pos >= self->size)
        {
            return lh_bool_false;
        }
        self->bit_buf |= lh_cast_static(lh_u64_t, self->data[self->byte_pos++]) << self->bit_count;
        self->bit_count += 8U;
    }
    return lh_bool_true;
}

lh_bool_t
lh_compress_brotli_bits_read(lh_compress_brotli_bits_t *self, lh_u32_t nbits, lh_u32_t *out)
{
    if (nbits == 0U)
    {
        *out = 0U;
        return lh_bool_true;
    }
    lh_return_ifn(lh_compress_brotli_bits_fill(self, nbits), lh_bool_false);
    *out = lh_cast_static(lh_u32_t, self->bit_buf & ((1ULL << nbits) - 1ULL));
    self->bit_buf >>= nbits;
    self->bit_count -= nbits;
    return lh_bool_true;
}

lh_bool_t
lh_compress_brotli_bits_align_zero(lh_compress_brotli_bits_t *self)
{
    const lh_u32_t rem = self->bit_count & 7U;
    if (rem != 0U)
    {
        const lh_u32_t pad = lh_cast_static(lh_u32_t, self->bit_buf & ((1ULL << rem) - 1ULL));
        if (pad != 0U)
        {
            return lh_bool_false;
        }
        self->bit_buf >>= rem;
        self->bit_count -= rem;
    }
    return lh_bool_true;
}

lh_bool_t
lh_compress_brotli_bits_read_aligned_bytes(lh_compress_brotli_bits_t *self, lh_byte_t *dst,
                                           lh_usize_t count)
{
    while (self->bit_count >= 8U && count > 0U)
    {
        *dst++ = lh_cast_static(lh_byte_t, self->bit_buf & 0xFFU);
        self->bit_buf >>= 8U;
        self->bit_count -= 8U;
        --count;
    }
    if (self->byte_pos + count > self->size)
    {
        return lh_bool_false;
    }
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        dst[i] = self->data[self->byte_pos++];
    }
    return lh_bool_true;
}

lh_bool_t
lh_compress_brotli_huff_build(lh_compress_brotli_huff_t *self, const lh_u8_t *lengths,
                              lh_u32_t num_syms)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(lengths) ||
                     num_syms > LH_COMPRESS_BROTLI_MAX_ALPHABET,
                 lh_bool_false);

    for (lh_u32_t i = 0U; i <= LH_COMPRESS_BROTLI_MAX_BITS; ++i)
    {
        self->counts[i] = 0U;
    }

    lh_u32_t non_zero = 0U;
    lh_u32_t single_sym = 0U;
    for (lh_u32_t i = 0U; i < num_syms; ++i)
    {
        const lh_u8_t len = lengths[i];
        lh_return_if(len > LH_COMPRESS_BROTLI_MAX_BITS, lh_bool_false);
        self->counts[len]++;
        if (len > 0U)
        {
            ++non_zero;
            single_sym = i;
        }
    }

    self->num_syms = lh_cast_static(lh_u16_t, num_syms);
    if (non_zero == 0U)
    {
        return lh_bool_false;
    }
    if (non_zero == 1U && lengths[single_sym] == 1U)
    {
        /* RFC 7932 single-symbol tree: bit-length 1 is encoded as 0-bit symbol in decode. */
        self->symbols[0] = lh_cast_static(lh_u16_t, single_sym);
        for (lh_u32_t k = 0U; k < LH_COMPRESS_BROTLI_LUT_SIZE; ++k)
        {
            self->lut[k] = lh_cast_static(lh_u16_t, single_sym);
        }
        return lh_bool_true;
    }

    lh_s32_t left = 1;
    for (lh_u32_t len = 1U; len <= LH_COMPRESS_BROTLI_MAX_BITS; ++len)
    {
        left <<= 1;
        left -= lh_cast_static(lh_s32_t, self->counts[len]);
        if (left < 0)
        {
            return lh_bool_false;
        }
    }
    if (left != 0)
    {
        return lh_bool_false;
    }

    lh_u16_t offs[LH_COMPRESS_BROTLI_MAX_BITS + 1U];
    offs[1] = 0U;
    for (lh_u32_t len = 1U; len < LH_COMPRESS_BROTLI_MAX_BITS; ++len)
    {
        offs[len + 1U] = lh_cast_static(lh_u16_t, offs[len] + self->counts[len]);
    }

    for (lh_u32_t sym = 0U; sym < num_syms; ++sym)
    {
        const lh_u8_t len = lengths[sym];
        if (len != 0U)
        {
            self->symbols[offs[len]++] = lh_cast_static(lh_u16_t, sym);
        }
    }

    for (lh_u32_t k = 0U; k < LH_COMPRESS_BROTLI_LUT_SIZE; ++k)
    {
        self->lut[k] = 0xFFFFU;
    }

    lh_u32_t code = 0U;
    lh_u32_t sidx = 0U;
    for (lh_u32_t len = 1U; len <= LH_COMPRESS_BROTLI_LUT_BITS; ++len)
    {
        const lh_u32_t cnt = self->counts[len];
        const lh_u32_t step = 1U << len;
        for (lh_u32_t c = 0U; c < cnt; ++c)
        {
            const lh_u16_t sym = self->symbols[sidx++];
            lh_u32_t rev = 0U;
            for (lh_u32_t b = 0U; b < len; ++b)
            {
                if ((code & (1U << (len - 1U - b))) != 0U)
                {
                    rev |= (1U << b);
                }
            }
            const lh_u16_t entry = lh_cast_static(lh_u16_t, (len << 12U) | sym);
            for (lh_u32_t fill = rev; fill < LH_COMPRESS_BROTLI_LUT_SIZE; fill += step)
            {
                self->lut[fill] = entry;
            }
            ++code;
        }
        code <<= 1U;
    }
    return lh_bool_true;
}

lh_bool_t
lh_compress_brotli_huff_read_sym(const lh_compress_brotli_huff_t *self,
                                 lh_compress_brotli_bits_t *bits, lh_u16_t *out_sym)
{
    while (bits->bit_count < LH_COMPRESS_BROTLI_LUT_BITS && bits->byte_pos < bits->size)
    {
        bits->bit_buf |= lh_cast_static(lh_u64_t, bits->data[bits->byte_pos++]) << bits->bit_count;
        bits->bit_count += 8U;
    }

    const lh_u16_t entry = self->lut[bits->bit_buf & (LH_COMPRESS_BROTLI_LUT_SIZE - 1U)];
    if (entry != 0xFFFFU)
    {
        const lh_u32_t len = entry >> 12U;
        if (bits->bit_count < len)
        {
            return lh_bool_false;
        }
        bits->bit_buf >>= len;
        bits->bit_count -= len;
        *out_sym = lh_cast_static(lh_u16_t, entry & 0x0FFFU);
        return lh_bool_true;
    }

    lh_s32_t code = 0;
    lh_s32_t first = 0;
    lh_s32_t index = 0;
    for (lh_u32_t len = 1U; len <= LH_COMPRESS_BROTLI_MAX_BITS; ++len)
    {
        if (bits->bit_count == 0U)
        {
            if (bits->byte_pos >= bits->size)
            {
                return lh_bool_false;
            }
            bits->bit_buf = lh_cast_static(lh_u64_t, bits->data[bits->byte_pos++]);
            bits->bit_count = 8U;
        }
        const lh_s32_t bit = lh_cast_static(lh_s32_t, bits->bit_buf & 1U);
        bits->bit_buf >>= 1U;
        --bits->bit_count;
        code |= bit;
        const lh_s32_t count = lh_cast_static(lh_s32_t, self->counts[len]);
        if (code - count < first)
        {
            *out_sym = self->symbols[index + (code - first)];
            return lh_bool_true;
        }
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    return lh_bool_false;
}

lh_bool_t
lh_compress_brotli_huff_read_tree(lh_compress_brotli_huff_t *self, lh_compress_brotli_bits_t *bits,
                                  lh_u32_t alphabet_size)
{
    lh_return_if(alphabet_size == 0U || alphabet_size > LH_COMPRESS_BROTLI_MAX_ALPHABET,
                 lh_bool_false);

    lh_u8_t lengths[LH_COMPRESS_BROTLI_MAX_ALPHABET];
    for (lh_u32_t i = 0U; i < alphabet_size; ++i)
    {
        lengths[i] = 0U;
    }

    lh_u32_t hskip = 0U;
    lh_return_ifn(lh_compress_brotli_bits_read(bits, 2U, &hskip), lh_bool_false);

    if (hskip == 1U)
    {
        lh_u32_t nsym_minus_1 = 0U;
        lh_return_ifn(lh_compress_brotli_bits_read(bits, 2U, &nsym_minus_1), lh_bool_false);
        const lh_u32_t nsym = nsym_minus_1 + 1U;

        lh_u32_t max_bits = 0U;
        while ((1U << max_bits) < alphabet_size)
        {
            ++max_bits;
        }

        lh_u32_t syms[4];
        for (lh_u32_t i = 0U; i < nsym; ++i)
        {
            lh_return_ifn(lh_compress_brotli_bits_read(bits, max_bits, &syms[i]), lh_bool_false);
            lh_return_if(syms[i] >= alphabet_size, lh_bool_false);
            for (lh_u32_t j = 0U; j < i; ++j)
            {
                lh_return_if(syms[i] == syms[j], lh_bool_false);
            }
        }

        if (nsym == 1U)
        {
            lengths[syms[0]] = 1U;
        }
        else if (nsym == 2U)
        {
            lengths[syms[0]] = 1U;
            lengths[syms[1]] = 1U;
        }
        else if (nsym == 3U)
        {
            lengths[syms[0]] = 1U;
            lengths[syms[1]] = 2U;
            lengths[syms[2]] = 2U;
        }
        else
        {
            lh_u32_t tree_select = 0U;
            lh_return_ifn(lh_compress_brotli_bits_read(bits, 1U, &tree_select), lh_bool_false);
            if (tree_select == 0U)
            {
                lengths[syms[0]] = 2U;
                lengths[syms[1]] = 2U;
                lengths[syms[2]] = 2U;
                lengths[syms[3]] = 2U;
            }
            else
            {
                lengths[syms[0]] = 1U;
                lengths[syms[1]] = 2U;
                lengths[syms[2]] = 3U;
                lengths[syms[3]] = 3U;
            }
        }
        return lh_compress_brotli_huff_build(self, lengths, alphabet_size);
    }

    lh_u8_t cl_lens[18];
    for (lh_u32_t i = 0U; i < 18U; ++i)
    {
        cl_lens[i] = 0U;
    }

    lh_s32_t space = 32;
    lh_u32_t num_cl = 0U;
    for (lh_u32_t i = hskip; i < 18U && space > 0; ++i)
    {
        const lh_u8_t idx = lh_brotli_cl_order[i];
        lh_u32_t len = 0U;
        lh_u32_t b2 = 0U;
        lh_return_ifn(lh_compress_brotli_bits_read(bits, 2U, &b2), lh_bool_false);
        if (b2 == 0U)
        {
            len = 0U;
        }
        else if (b2 == 1U)
        {
            len = 4U;
        }
        else if (b2 == 2U)
        {
            len = 3U;
        }
        else
        {
            lh_u32_t b1 = 0U;
            lh_return_ifn(lh_compress_brotli_bits_read(bits, 1U, &b1), lh_bool_false);
            if (b1 == 0U)
            {
                len = 2U;
            }
            else
            {
                lh_u32_t b0 = 0U;
                lh_return_ifn(lh_compress_brotli_bits_read(bits, 1U, &b0), lh_bool_false);
                len = (b0 == 0U) ? 1U : 5U;
            }
        }
        cl_lens[idx] = lh_cast_static(lh_u8_t, len);
        if (len != 0U)
        {
            space -= (32 >> len);
            ++num_cl;
        }
    }

    lh_return_if(num_cl == 0U || (num_cl > 1U && space != 0), lh_bool_false);

    lh_compress_brotli_huff_t cl_tree;
    if (num_cl == 1U)
    {
        for (lh_u32_t i = 0U; i < 18U; ++i)
        {
            if (cl_lens[i] != 0U)
            {
                cl_lens[i] = 1U;
            }
        }
    }
    lh_return_ifn(lh_compress_brotli_huff_build(&cl_tree, cl_lens, 18U), lh_bool_false);

    lh_u32_t sym = 0U;
    lh_u8_t prev_len = 8U;
    lh_u32_t repeat = 0U;
    lh_u8_t repeat_len = 0U;
    lh_s32_t rem_space = 32768;

    while (sym < alphabet_size && rem_space > 0)
    {
        lh_u16_t code = 0U;
        lh_return_ifn(lh_compress_brotli_huff_read_sym(&cl_tree, bits, &code), lh_bool_false);
        if (code < 16U)
        {
            repeat = 0U;
            lengths[sym++] = lh_cast_static(lh_u8_t, code);
            if (code != 0U)
            {
                prev_len = lh_cast_static(lh_u8_t, code);
                rem_space -= (32768 >> code);
            }
        }
        else
        {
            const lh_u32_t extra_bits = (code == 16U) ? 2U : 3U;
            const lh_u8_t target = (code == 16U) ? prev_len : 0U;
            lh_u32_t extra = 0U;
            lh_return_ifn(lh_compress_brotli_bits_read(bits, extra_bits, &extra), lh_bool_false);
            if (repeat_len != target || repeat == 0U)
            {
                repeat = 0U;
                repeat_len = target;
            }
            const lh_u32_t old_repeat = repeat;
            if (repeat > 0U)
            {
                repeat -= 2U;
                repeat <<= extra_bits;
            }
            repeat += extra + 3U;
            const lh_u32_t delta = repeat - old_repeat;
            lh_return_if(sym + delta > alphabet_size, lh_bool_false);
            for (lh_u32_t r = 0U; r < delta; ++r)
            {
                lengths[sym++] = repeat_len;
            }
            if (repeat_len != 0U)
            {
                rem_space -= lh_cast_static(lh_s32_t, delta) * (32768 >> repeat_len);
            }
        }
    }

    lh_return_if(rem_space != 0, lh_bool_false);
    return lh_compress_brotli_huff_build(self, lengths, alphabet_size);
}

lh_bool_t
lh_compress_brotli_read_block_len(const lh_compress_brotli_huff_t *huff,
                                  lh_compress_brotli_bits_t *bits, lh_u32_t *out_len)
{
    lh_u16_t code = 0U;
    lh_return_ifn(lh_compress_brotli_huff_read_sym(huff, bits, &code), lh_bool_false);
    lh_return_if(code >= 26U, lh_bool_false);
    lh_u32_t extra = 0U;
    lh_return_ifn(lh_compress_brotli_bits_read(bits, lh_brotli_blen_extra[code], &extra),
                  lh_bool_false);
    *out_len = lh_brotli_blen_base[code] + extra;
    return lh_bool_true;
}

lh_bool_t
lh_compress_brotli_decode_iac(lh_u16_t code, lh_compress_brotli_bits_t *bits,
                              lh_u32_t *out_insert_len, lh_u32_t *out_copy_len,
                              lh_bool_t *out_dist_zero)
{
    lh_return_if(code >= 704U, lh_bool_false);
    const lh_u32_t blk = code >> 6U;
    const lh_u32_t ins_code = lh_brotli_iac_ins_lut[blk] + ((code >> 3U) & 7U);
    const lh_u32_t copy_code = lh_brotli_iac_copy_lut[blk] + (code & 7U);

    lh_u32_t ins_extra = 0U;
    lh_u32_t copy_extra = 0U;
    lh_return_ifn(lh_compress_brotli_bits_read(bits, lh_brotli_ins_extra[ins_code], &ins_extra),
                  lh_bool_false);
    lh_return_ifn(lh_compress_brotli_bits_read(bits, lh_brotli_copy_extra[copy_code], &copy_extra),
                  lh_bool_false);

    *out_insert_len = lh_brotli_ins_base[ins_code] + ins_extra;
    *out_copy_len = lh_brotli_copy_base[copy_code] + copy_extra;
    *out_dist_zero = (code < 128U) ? lh_bool_true : lh_bool_false;
    return lh_bool_true;
}

lh_bool_t
lh_compress_brotli_read_varlen(lh_compress_brotli_bits_t *bits, lh_u32_t *out_val)
{
    lh_u32_t flag = 0U;
    lh_return_ifn(lh_compress_brotli_bits_read(bits, 1U, &flag), lh_bool_false);
    if (flag == 0U)
    {
        *out_val = 1U;
        return lh_bool_true;
    }
    lh_u32_t nbits = 0U;
    lh_return_ifn(lh_compress_brotli_bits_read(bits, 3U, &nbits), lh_bool_false);
    lh_u32_t extra = 0U;
    lh_return_ifn(lh_compress_brotli_bits_read(bits, nbits, &extra), lh_bool_false);
    *out_val = 1U + (1U << nbits) + extra;
    return lh_bool_true;
}

lh_bool_t
lh_compress_brotli_read_context_map(lh_compress_brotli_bits_t *bits, lh_u32_t map_size,
                                    lh_u32_t num_trees, lh_u8_t *out_map)
{
    if (num_trees <= 1U)
    {
        for (lh_u32_t i = 0U; i < map_size; ++i)
        {
            out_map[i] = 0U;
        }
        return lh_bool_true;
    }

    lh_u32_t rle_flag = 0U;
    lh_return_ifn(lh_compress_brotli_bits_read(bits, 1U, &rle_flag), lh_bool_false);
    lh_u32_t rlemax = 0U;
    if (rle_flag != 0U)
    {
        lh_return_ifn(lh_compress_brotli_bits_read(bits, 4U, &rlemax), lh_bool_false);
        ++rlemax;
    }

    lh_compress_brotli_huff_t huff;
    lh_return_ifn(lh_compress_brotli_huff_read_tree(&huff, bits, num_trees + rlemax),
                  lh_bool_false);

    lh_u32_t idx = 0U;
    while (idx < map_size)
    {
        lh_u16_t sym = 0U;
        lh_return_ifn(lh_compress_brotli_huff_read_sym(&huff, bits, &sym), lh_bool_false);
        if (sym == 0U)
        {
            out_map[idx++] = 0U;
        }
        else if (sym <= rlemax)
        {
            const lh_u32_t reps_base = 1U << sym;
            lh_u32_t extra = 0U;
            lh_return_ifn(lh_compress_brotli_bits_read(bits, sym, &extra), lh_bool_false);
            const lh_u32_t reps = reps_base + extra;
            lh_return_if(idx + reps > map_size, lh_bool_false);
            for (lh_u32_t r = 0U; r < reps; ++r)
            {
                out_map[idx++] = 0U;
            }
        }
        else
        {
            out_map[idx++] = lh_cast_static(lh_u8_t, sym - rlemax);
        }
    }

    lh_u32_t imtf = 0U;
    lh_return_ifn(lh_compress_brotli_bits_read(bits, 1U, &imtf), lh_bool_false);
    if (imtf != 0U)
    {
        lh_u8_t mtf[256];
        for (lh_u32_t i = 0U; i < 256U; ++i)
        {
            mtf[i] = lh_cast_static(lh_u8_t, i);
        }
        for (lh_u32_t i = 0U; i < map_size; ++i)
        {
            const lh_u8_t v = out_map[i];
            const lh_u8_t val = mtf[v];
            for (lh_u32_t j = v; j > 0U; --j)
            {
                mtf[j] = mtf[j - 1U];
            }
            mtf[0] = val;
            out_map[i] = val;
        }
    }

    return lh_bool_true;
}

lh_bool_t
lh_compress_brotli_step_block_type(lh_compress_brotli_bits_t *bits,
                                   const lh_compress_brotli_huff_t *btype_tree,
                                   const lh_compress_brotli_huff_t *blen_tree, lh_u32_t nbltypes,
                                   lh_u32_t *cur_type, lh_u32_t *prev_type, lh_u32_t *rem_len)
{
    if (*rem_len == 0U)
    {
        lh_u16_t bt = 0U;
        lh_return_ifn(lh_compress_brotli_huff_read_sym(btype_tree, bits, &bt), lh_bool_false);
        lh_u32_t next_bt = bt;
        if (bt == 0U)
        {
            next_bt = *prev_type;
        }
        else if (bt == 1U)
        {
            next_bt = (*cur_type + 1U) % nbltypes;
        }
        else
        {
            next_bt = bt - 2U;
        }
        *prev_type = *cur_type;
        *cur_type = next_bt;
        lh_return_ifn(lh_compress_brotli_read_block_len(blen_tree, bits, rem_len), lh_bool_false);
    }
    --(*rem_len);
    return lh_bool_true;
}
