/**
 * @file adler.cpp
 * @brief Adler-32 test vectors.
 */

#include <gtest/gtest.h>
#include <lh/core/hash/adler.h>

#include <vector>

TEST(hash_adler32, standard_vectors_and_incremental_updates)
{
    const char text[] = "Wikipedia";
    EXPECT_EQ(lh_hash_adler32(nullptr, 0U), LH_HASH_ADLER32_INITIAL);
    EXPECT_EQ(lh_hash_adler32(text, 9U), 0x11E60398U);
    const lh_u32_t first = lh_hash_adler32_update(LH_HASH_ADLER32_INITIAL, text, 4U);
    EXPECT_EQ(lh_hash_adler32_update(first, text + 4, 5U), 0x11E60398U);
    EXPECT_EQ(lh_hash_adler32_update(first, nullptr, 0U), first);
}

TEST(hash_adler32, the_largest_bytes_do_not_overflow_a_block)
{
    const std::vector<lh_byte_t> bytes(3U * LH_HASH_ADLER32_BLOCK_MAX + 7U, 0xFFU);
    lh_u32_t low = 1U;
    lh_u32_t high = 0U;

    for (const lh_byte_t byte : bytes)
    {
        low = (low + byte) % LH_HASH_ADLER32_MODULUS;
        high = (high + low) % LH_HASH_ADLER32_MODULUS;
    }
    EXPECT_EQ(lh_hash_adler32(bytes.data(), bytes.size()), (high << 16U) | low);
}
