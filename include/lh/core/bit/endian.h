/**
 * @file endian.h
 * @brief Pack/unpack an integer to/from big-endian or little-endian bytes.
 *
 * Writing `value >> 8` / `value & 0xFF` by hand at every call site that needs
 * to hand a 16-bit field to a wire format (a socket address's port today; any
 * future length-prefixed or fixed-header protocol tomorrow) is exactly the
 * kind of small, easy-to-subtly-reimplement primitive this library prefers to
 * name once — see `lh/core/bit/scan.h` for the same reasoning applied to
 * bit-scan.
 *
 * Named `pack`/`unpack` for the wire-byte conversion itself
 * (integer value <-> serialized bytes), not `to_be16`/`from_be16`.
 *
 * Every access is one machine word (::lh_memory_load_u32 and its siblings),
 * reversed first when the CPU's byte order is not the wanted one
 * (::LH_BIT_BIG_ENDIAN). Four byte stores are four slots of the store port,
 * and whether the compiler merges them into one is a coin flip that depends on
 * what produces the values around them: measured on the pixel loop of
 * lh/core/draw/target.h, the same source wrote a pixel with one instruction in
 * one build and with four in another. The four cost about two cycles a pixel
 * — a 472 x 312 translucent fill went from 645 µs to 555 µs when the store
 * became one word (i7-3770K, GCC 16.1 `-O3` with LTO).
 *
 * Every function here is ::LH_ATTRIBUTE_FORCE_INLINE: a word access and a
 * byte reversal is exactly the kind of tiny, hot operation a real cross-TU
 * call would cost more than.
 */

#ifndef LH_BIT_ENDIAN_H
#define LH_BIT_ENDIAN_H

#include <lh/core/assert/runtime.h>
#include <lh/core/bit/bswap.h>
#include <lh/core/bit/half.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/memory/word.h>

/**
 * @def LH_BIT_BIG_ENDIAN
 * @brief 1 when the lowest address holds the most significant byte of a word.
 */
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#    define LH_BIT_BIG_ENDIAN 1
#else
#    define LH_BIT_BIG_ENDIAN 0
#endif

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Write @p value into @p out as two big-endian bytes.
 *
 * @param value Value to pack.
 * @param out   Destination for exactly 2 bytes (`out[0]` is the most
 *              significant byte).
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_void
lh_bit_pack_be16(lh_u16_t value, lh_byte_ptr out)
{
    lh_assert_runtime_ref(out);
#if LH_BIT_BIG_ENDIAN
    lh_memory_store_u16(out, value);
#else
    lh_memory_store_u16(out, lh_bit_bswap_u16(value));
#endif
}

/**
 * @brief Read two big-endian bytes back into a value.
 *
 * Inverse of ::lh_bit_pack_be16.
 *
 * @param in Source of exactly 2 bytes (`in[0]` is the most significant byte).
 * @return The packed value.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u16_t
lh_bit_unpack_be16(const lh_byte_ptr in)
{
    lh_assert_runtime_ref(in);
#if LH_BIT_BIG_ENDIAN
    return lh_memory_load_u16(in);
#else
    return lh_bit_bswap_u16(lh_memory_load_u16(in));
#endif
}

/**
 * @brief Write @p value into @p out as two big-endian bytes at an address
 *        aligned to 2 bytes.
 *
 * The twin of ::lh_bit_pack_be16 for a 16-bit field of a structure that is
 * itself word-aligned (a plane's map cell): where the any-address form is two
 * byte stores on a strict-alignment CPU, this one is a single 16-bit store.
 * Measured on the Mega Drive stand (68000): a row of 8 cells of a plane's map
 * went from 45 to 25 cycles a cell.
 *
 * @param value Value to pack.
 * @param out   Destination for exactly 2 bytes, aligned to 2 bytes (`out[0]`
 *              is the most significant byte).
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_void
lh_bit_pack_be16_aligned(lh_u16_t value, lh_ptr out)
{
    lh_assert_runtime_ref(out);
#if LH_BIT_BIG_ENDIAN
    lh_memory_word_store_u16(out, value);
#else
    lh_memory_word_store_u16(out, lh_bit_bswap_u16(value));
#endif
}

/**
 * @brief Read two big-endian bytes back into a value at an address aligned to
 *        2 bytes.
 *
 * Inverse of ::lh_bit_pack_be16_aligned.
 *
 * @param in Source of exactly 2 bytes, aligned to 2 bytes (`in[0]` is the most
 *           significant byte).
 * @return The packed value.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u16_t
lh_bit_unpack_be16_aligned(const lh_ptr in)
{
    lh_assert_runtime_ref(in);
#if LH_BIT_BIG_ENDIAN
    return lh_memory_word_load_u16(in);
#else
    return lh_bit_bswap_u16(lh_memory_word_load_u16(in));
#endif
}

/**
 * @brief Write @p value into @p out as two little-endian bytes.
 *
 * @param value Value to pack.
 * @param out   Destination for exactly 2 bytes (`out[0]` is the least
 *              significant byte).
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_void
lh_bit_pack_le16(lh_u16_t value, lh_byte_ptr out)
{
    lh_assert_runtime_ref(out);
#if LH_BIT_BIG_ENDIAN
#    if defined(__m68k__)
    /* Strict-alignment big-endian CPUs already emit byte accesses for unaligned
       loads/stores; writing in little-endian order avoids a redundant bswap. */
    out[0] = lh_cast_static(lh_byte_t, value);
    out[1] = lh_cast_static(lh_byte_t, lh_bit_shr(value, 8U));
#    else
    lh_memory_store_u16(out, lh_bit_bswap_u16(value));
#    endif
#else
    lh_memory_store_u16(out, value);
#endif
}

/**
 * @brief Read two little-endian bytes back into a value.
 *
 * Inverse of ::lh_bit_pack_le16.
 *
 * @param in Source of exactly 2 bytes (`in[0]` is the least significant byte).
 * @return The packed value.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u16_t
lh_bit_unpack_le16(const lh_byte_ptr in)
{
    lh_assert_runtime_ref(in);
#if LH_BIT_BIG_ENDIAN
#    if LH_COMPILER_TYPE_IS_GCC_LIKE && defined(__m68k__)
    /* GCC's bswap pass turns (in[0] | (in[1] << 8)) back into an unaligned BE
       load followed by ror.w #8; reading high byte then low byte avoids it. */
    lh_u16_t value;
    __asm__("move.b %2, %0\n\t"
            "lsl.w #8, %0\n\t"
            "move.b %1, %0"
            : "=&d"(value)
            : "m"(in[0]), "m"(in[1]));
    return value;
#    else
    return lh_bit_bswap_u16(lh_memory_load_u16(in));
#    endif
#else
    return lh_memory_load_u16(in);
#endif
}

/**
 * @brief Read three little-endian bytes into the low 24 bits of a value.
 *
 * For a 24-bit field inside a longer encoding, where a 32-bit read would run
 * past the end (the last limb of a curve25519 field element). Three bytes have
 * no word type, so this one stays byte-wise.
 *
 * @param in Source of exactly 3 bytes (`in[0]` is the least significant byte).
 * @return The value, below 2^24.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u32_t
lh_bit_unpack_le24(const lh_byte_ptr in)
{
    lh_assert_runtime_ref(in);
    return lh_bit_or(
        lh_bit_or(lh_cast_static(lh_u32_t, in[0]), lh_bit_shl(lh_cast_static(lh_u32_t, in[1]), 8)),
        lh_bit_shl(lh_cast_static(lh_u32_t, in[2]), 16));
}

/**
 * @brief Write @p value into @p out as four big-endian bytes.
 *
 * @param value Value to pack.
 * @param out   Destination for exactly 4 bytes (`out[0]` is the most
 *              significant byte).
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_void
lh_bit_pack_be32(lh_u32_t value, lh_byte_ptr out)
{
    lh_assert_runtime_ref(out);
#if LH_BIT_BIG_ENDIAN
    lh_memory_store_u32(out, value);
#else
    lh_memory_store_u32(out, lh_bit_bswap_u32(value));
#endif
}

/**
 * @brief Read four big-endian bytes back into a value.
 *
 * Inverse of ::lh_bit_pack_be32.
 *
 * @param in Source of exactly 4 bytes (`in[0]` is the most significant byte).
 * @return The packed value.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u32_t
lh_bit_unpack_be32(const lh_byte_ptr in)
{
    lh_assert_runtime_ref(in);
#if LH_BIT_BIG_ENDIAN
    return lh_memory_load_u32(in);
#else
    return lh_bit_bswap_u32(lh_memory_load_u32(in));
#endif
}

/**
 * @brief Write @p value into @p out as four little-endian bytes.
 *
 * @param value Value to pack.
 * @param out   Destination for exactly 4 bytes (`out[0]` is the least
 *              significant byte).
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_void
lh_bit_pack_le32(lh_u32_t value, lh_byte_ptr out)
{
    lh_assert_runtime_ref(out);
#if LH_BIT_BIG_ENDIAN
#    if defined(__m68k__)
    lh_bit_pack_le16(lh_cast_static(lh_u16_t, value), out);
    lh_bit_pack_le16(lh_cast_static(lh_u16_t, lh_bit_shr(value, 16U)),
                     lh_ptr_add_by_offset(lh_byte_t, out, 2U));
#    else
    lh_memory_store_u32(out, lh_bit_bswap_u32(value));
#    endif
#else
    lh_memory_store_u32(out, value);
#endif
}

/**
 * @brief Read four little-endian bytes back into a value.
 *
 * Inverse of ::lh_bit_pack_le32.
 *
 * @param in Source of exactly 4 bytes (`in[0]` is the least significant byte).
 * @return The packed value.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u32_t
lh_bit_unpack_le32(const lh_byte_ptr in)
{
    lh_assert_runtime_ref(in);
#if LH_BIT_BIG_ENDIAN
#    if LH_COMPILER_TYPE_IS_GCC_LIKE && defined(__m68k__)
    lh_u32_t value;
    __asm__("move.b %4, %0\n\t"
            "lsl.w #8, %0\n\t"
            "move.b %3, %0\n\t"
            "swap %0\n\t"
            "move.b %2, %0\n\t"
            "lsl.w #8, %0\n\t"
            "move.b %1, %0"
            : "=&d"(value)
            : "m"(in[0]), "m"(in[1]), "m"(in[2]), "m"(in[3]));
    return value;
#    else
    return lh_bit_bswap_u32(lh_memory_load_u32(in));
#    endif
#else
    return lh_memory_load_u32(in);
#endif
}

/**
 * @brief Write @p value into @p out as eight big-endian bytes.
 *
 * @param value Value to pack.
 * @param out   Destination for exactly 8 bytes (`out[0]` is the most
 *              significant byte).
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_void
lh_bit_pack_be64(lh_u64_t value, lh_byte_ptr out)
{
    lh_assert_runtime_ref(out);
#if LH_BIT_BIG_ENDIAN
    lh_memory_store_u64(out, value);
#else
    lh_memory_store_u64(out, lh_bit_bswap_u64(value));
#endif
}

/**
 * @brief Read eight big-endian bytes back into a value.
 *
 * Inverse of ::lh_bit_pack_be64.
 *
 * @param in Source of exactly 8 bytes (`in[0]` is the most significant byte).
 * @return The packed value.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u64_t
lh_bit_unpack_be64(const lh_byte_ptr in)
{
    lh_assert_runtime_ref(in);
#if LH_BIT_BIG_ENDIAN
    return lh_memory_load_u64(in);
#else
    return lh_bit_bswap_u64(lh_memory_load_u64(in));
#endif
}

/**
 * @brief Write @p value into @p out as eight little-endian bytes.
 *
 * @param value Value to pack.
 * @param out   Destination for exactly 8 bytes (`out[0]` is the least
 *              significant byte).
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_void
lh_bit_pack_le64(lh_u64_t value, lh_byte_ptr out)
{
    lh_assert_runtime_ref(out);
#if LH_BIT_BIG_ENDIAN
    lh_memory_store_u64(out, lh_bit_bswap_u64(value));
#else
    lh_memory_store_u64(out, value);
#endif
}

/**
 * @brief Read eight little-endian bytes back into a value.
 *
 * Inverse of ::lh_bit_pack_le64.
 *
 * @param in Source of exactly 8 bytes (`in[0]` is the least significant byte).
 * @return The packed value.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_u64_t
lh_bit_unpack_le64(const lh_byte_ptr in)
{
    lh_assert_runtime_ref(in);
#if LH_BIT_BIG_ENDIAN
    return lh_bit_bswap_u64(lh_memory_load_u64(in));
#else
    return lh_memory_load_u64(in);
#endif
}

/**
 * @brief Read @p count little-endian 32-bit words from @p in, the first word from
 *        the first four bytes.
 *
 * A big number kept as 32-bit limbs, lowest first (a scalar modulo L).
 *
 * @param out   Destination of @p count words; must not be null.
 * @param in    Source of 4 * @p count bytes; must not be null.
 * @param count Words to read.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_void
lh_bit_unpack_le32_words(lh_u32_t *out, const lh_byte_ptr in, lh_usize_t count)
{
    lh_assert_runtime_ref(out);
    for (lh_usize_t i = 0U; i < count; i = lh_math_add_one(i))
    {
        out[i] = lh_bit_unpack_le32(in + i * 4U);
    }
}

/**
 * @brief Write @p count 32-bit words into @p out as little-endian bytes, the first
 *        word into the first four bytes. Inverse of ::lh_bit_unpack_le32_words.
 *
 * @param words Source of @p count words; must not be null.
 * @param count Words to write.
 * @param out   Destination of 4 * @p count bytes; must not be null.
 */
LH_ATTRIBUTE_FORCE_INLINE
lh_void
lh_bit_pack_le32_words(const lh_u32_t *words, lh_usize_t count, lh_byte_ptr out)
{
    lh_assert_runtime_ref(words);
    for (lh_usize_t i = 0U; i < count; i = lh_math_add_one(i))
    {
        lh_bit_pack_le32(words[i], out + i * 4U);
    }
}

LH_COMPILER_EXTERN_C_END

#endif /* LH_BIT_ENDIAN_H */
