/**
 * @file adler.c
 * @brief Implementation of `lh/core/hash/adler.h`.
 */

#include <lh/core/hash/adler.h>

lh_u32_t
lh_hash_adler32_update(lh_u32_t adler, const lh_ptr data, lh_usize_t size)
{
    const lh_byte_t *at = lh_cast_static(const lh_byte_t *, data);
    lh_u32_t low = adler & 0xFFFFU;
    lh_u32_t high = adler >> 16U;

    while (size > 0U)
    {
        /* The remainders are taken once a block: a division per byte is what makes
           the naive form slow. */
        const lh_usize_t block = lh_math_min(size, LH_HASH_ADLER32_BLOCK_MAX);

        for (lh_usize_t i = 0U; i < block; ++i)
        {
            low += at[i];
            high += low;
        }
        low %= LH_HASH_ADLER32_MODULUS;
        high %= LH_HASH_ADLER32_MODULUS;
        at += block;
        size -= block;
    }
    return (high << 16U) | low;
}

lh_u32_t
lh_hash_adler32(const lh_ptr data, lh_usize_t size)
{
    return lh_hash_adler32_update(LH_HASH_ADLER32_INITIAL, data, size);
}
