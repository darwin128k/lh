/**
 * @file huffman.c
 * @brief Implementation of `lh/core/draw/jpeg/huffman.h`.
 */

#include <lh/core/draw/jpeg/huffman.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/memory/std.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_draw_jpeg_huffman_is_valid(const lh_draw_jpeg_huffman_t *self)
{
    lh_assert_runtime_ref(self);
    return self->valid;
}

lh_bool_t
lh_draw_jpeg_huffman_try_build(lh_draw_jpeg_huffman_t *self, const lh_byte_t counts[16],
                               const lh_byte_t *symbols, lh_usize_t sym_count)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(counts) || lh_null_eq(symbols) || sym_count > 256U,
                 lh_bool_false);

    self->valid = lh_bool_false;
    lh_memory_std_set(self->fast_len, 0U, sizeof(self->fast_len));
    lh_memory_std_set(self->fast_sym, 0U, sizeof(self->fast_sym));

    lh_usize_t total = 0U;
    for (lh_usize_t i = 0U; i < 16U; ++i)
    {
        total += counts[i];
    }
    lh_return_if(total > sym_count || total > 256U, lh_bool_false);

    lh_usize_t k = 0U;
    for (lh_usize_t i = 0U; i < 16U; ++i)
    {
        for (lh_usize_t j = 0U; j < counts[i]; ++j)
        {
            self->size[k++] = lh_cast_static(lh_byte_t, i + 1U);
        }
    }
    self->size[k] = 0U;
    if (total > 0U)
    {
        lh_memory_std_copy(self->symbols, symbols, total);
    }

    lh_u32_t code = 0U;
    k = 0U;
    for (lh_usize_t len = 1U; len <= 16U; ++len)
    {
        self->valoffset[len] = lh_cast_static(lh_s32_t, k) - lh_cast_static(lh_s32_t, code);
        while (self->size[k] == len)
        {
            self->code[k] = lh_cast_static(lh_u16_t, code);
            ++code;
            ++k;
        }
        if (code == 0U || (code - 1U) >= (1U << len))
        {
            self->maxcode[len] = -1;
        }
        else
        {
            /* Shift left by (16 - len) for 16-bit MSB comparison. */
            self->maxcode[len] = lh_cast_static(lh_s32_t, code << (16U - len));
        }
        code <<= 1U;
    }
    self->maxcode[17] = 0x10000;

    for (lh_usize_t i = 0U; i < total; ++i)
    {
        const lh_usize_t len = self->size[i];
        if (len <= 8U)
        {
            const lh_usize_t shift = 8U - len;
            const lh_usize_t base = lh_cast_static(lh_usize_t, self->code[i]) << shift;
            const lh_usize_t fill = 1U << shift;
            for (lh_usize_t j = 0U; j < fill; ++j)
            {
                self->fast_len[base + j] = lh_cast_static(lh_byte_t, len);
                self->fast_sym[base + j] = self->symbols[i];
            }
        }
    }

    self->valid = lh_bool_true;
    return lh_bool_true;
}
