/**
 * @file bits.c
 * @brief Implementation of `lh/core/draw/jpeg/bits.h`.
 */

#include <lh/core/draw/jpeg/bits.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

lh_void
lh_draw_jpeg_bits_init(lh_draw_jpeg_bits_t *self, const lh_byte_t *data, lh_usize_t size)
{
    lh_assert_runtime_ref(self);
    self->data = data;
    self->size = size;
    self->pos = 0U;
    self->buf = 0U;
    self->count = 0U;
    self->marker = 0U;
    self->has_marker = lh_bool_false;
}

lh_void
lh_draw_jpeg_bits_fill(lh_draw_jpeg_bits_t *self)
{
    while (self->count <= 24U)
    {
        lh_byte_t b = 0U;
        if (self->has_marker || self->pos >= self->size)
        {
            break;
        }
        b = self->data[self->pos++];
        if (b == 0xFFU)
        {
            while (self->pos < self->size && self->data[self->pos] == 0xFFU)
            {
                ++self->pos;
            }
            if (self->pos >= self->size)
            {
                self->has_marker = lh_bool_true;
                break;
            }
            const lh_byte_t next = self->data[self->pos++];
            if (next != 0x00U)
            {
                self->marker = next;
                self->has_marker = lh_bool_true;
                break;
            }
        }
        self->buf |= lh_cast_static(lh_u32_t, b) << (24U - self->count);
        self->count = lh_cast_static(lh_u8_t, self->count + 8U);
    }
}

lh_bool_t
lh_draw_jpeg_bits_try_read(lh_draw_jpeg_bits_t *self, lh_u8_t nbits, lh_u16_t *out)
{
    lh_return_if(nbits > 16U, lh_bool_false);
    if (nbits == 0U)
    {
        *out = 0U;
        return lh_bool_true;
    }
    lh_draw_jpeg_bits_fill(self);
    lh_return_if(self->count < nbits, lh_bool_false);

    *out = lh_cast_static(lh_u16_t, self->buf >> (32U - nbits));
    self->buf <<= nbits;
    self->count = lh_cast_static(lh_u8_t, self->count - nbits);
    return lh_bool_true;
}

lh_bool_t
lh_draw_jpeg_bits_try_read_signed(lh_draw_jpeg_bits_t *self, lh_u8_t nbits, lh_s32_t *out)
{
    lh_u16_t raw = 0U;
    lh_return_ifn(lh_draw_jpeg_bits_try_read(self, nbits, lh_addr_of(raw)), lh_bool_false);
    if (nbits == 0U)
    {
        *out = 0;
        return lh_bool_true;
    }
    const lh_s32_t half = lh_cast_static(lh_s32_t, 1U << (nbits - 1U));
    const lh_s32_t v = lh_cast_static(lh_s32_t, raw);
    *out = v < half ? (v + 1 - (1 << nbits)) : v;
    return lh_bool_true;
}

lh_bool_t
lh_draw_jpeg_bits_try_decode_huffman(lh_draw_jpeg_bits_t *self,
                                     const lh_draw_jpeg_huffman_t *table, lh_byte_t *out_sym)
{
    lh_return_if(lh_null_eq(table) || !lh_draw_jpeg_huffman_is_valid(table), lh_bool_false);
    lh_draw_jpeg_bits_fill(self);
    lh_return_if(self->count == 0U, lh_bool_false);

    const lh_u8_t peek8 = lh_cast_static(lh_u8_t, self->buf >> 24U);
    const lh_u8_t flen = table->fast_len[peek8];
    if (flen != 0U && flen <= self->count)
    {
        *out_sym = table->fast_sym[peek8];
        self->buf <<= flen;
        self->count = lh_cast_static(lh_u8_t, self->count - flen);
        return lh_bool_true;
    }

    const lh_s32_t peek16 = lh_cast_static(lh_s32_t, self->buf >> 16U);
    lh_usize_t len = 1U;
    while (len <= 16U && peek16 >= table->maxcode[len])
    {
        ++len;
    }
    lh_return_if(len > 16U || len > self->count, lh_bool_false);

    const lh_u32_t code = self->buf >> (32U - len);
    const lh_s32_t idx = lh_cast_static(lh_s32_t, code) + table->valoffset[len];
    lh_return_if(idx < 0 || idx >= 256, lh_bool_false);

    *out_sym = table->symbols[idx];
    self->buf <<= len;
    self->count = lh_cast_static(lh_u8_t, self->count - len);
    return lh_bool_true;
}

lh_bool_t
lh_draw_jpeg_bits_try_restart(lh_draw_jpeg_bits_t *self)
{
    if (!self->has_marker)
    {
        while (self->pos < self->size)
        {
            if (self->data[self->pos++] == 0xFFU)
            {
                while (self->pos < self->size && self->data[self->pos] == 0xFFU)
                {
                    ++self->pos;
                }
                if (self->pos < self->size)
                {
                    const lh_byte_t m = self->data[self->pos++];
                    if (m != 0x00U)
                    {
                        self->marker = m;
                        self->has_marker = lh_bool_true;
                        break;
                    }
                }
            }
        }
    }
    lh_return_if(!self->has_marker || self->marker < 0xD0U || self->marker > 0xD7U, lh_bool_false);
    self->buf = 0U;
    self->count = 0U;
    self->has_marker = lh_bool_false;
    self->marker = 0U;
    return lh_bool_true;
}
