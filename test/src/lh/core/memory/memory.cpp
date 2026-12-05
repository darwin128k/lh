#include <gtest/gtest.h>

#include <lh/expect/death.h>
#include <lh/core/memory.h>
#include <lh/core/util/memory.h>

#include <cstdlib>
#include <cstring>

namespace
{

TEST(memory_copy, destination_smaller_truncates)
{
    lh_byte_t dst[2] = {};
    const lh_byte_t src[] = {1, 2, 3, 4};
    lh_ptr end = lh_memory_copy(dst, 2, src, 4);
    EXPECT_EQ(end, static_cast<lh_ptr>(dst + 2));
    EXPECT_EQ(dst[0], 1);
    EXPECT_EQ(dst[1], 2);
}

TEST(memory_copy, source_smaller_copies_only_source_length)
{
    lh_byte_t dst[8] = {};
    const lh_byte_t src[] = {9, 8};
    lh_ptr end = lh_memory_copy(dst, 8, src, 2);
    EXPECT_EQ(end, static_cast<lh_ptr>(dst + 2));
    EXPECT_EQ(dst[0], 9);
    EXPECT_EQ(dst[1], 8);
    EXPECT_EQ(dst[2], 0);
}

TEST(memory_copy_rev, min_length_and_reversed_in_destination)
{
    lh_byte_t dst[8] = {};
    const lh_byte_t src[] = {1, 2, 3, 4};
    lh_ptr end = lh_memory_copy_rev(dst, 3, src, 4);
    EXPECT_EQ(end, static_cast<lh_ptr>(dst + 3));
    EXPECT_EQ(dst[0], 3);
    EXPECT_EQ(dst[1], 2);
    EXPECT_EQ(dst[2], 1);
    EXPECT_EQ(dst[3], 0);
}

TEST(memory_rcopy, overlapping_backward_copy_respects_min_size)
{
    lh_byte_t v[] = {1, 2, 3, 4, 5};
    lh_ptr r = lh_memory_rcopy(v + 1, 4, v, 5);
    EXPECT_EQ(r, static_cast<lh_ptr>(v + 1));
    EXPECT_EQ(v[0], 1);
    EXPECT_EQ(v[1], 1);
    EXPECT_EQ(v[2], 2);
    EXPECT_EQ(v[3], 3);
    EXPECT_EQ(v[4], 4);
}

TEST(memory_move, forward_overlap_with_bounded_length)
{
    lh_byte_t buf[] = {1, 2, 3, 4, 5, 6, 7, 8};
    lh_ptr end = lh_memory_move(buf + 2, 6, buf, 8);
    EXPECT_EQ(end, static_cast<lh_ptr>(buf + 8));
    EXPECT_EQ(buf[0], 1);
    EXPECT_EQ(buf[1], 2);
    EXPECT_EQ(buf[2], 1);
    EXPECT_EQ(buf[3], 2);
    EXPECT_EQ(buf[4], 3);
    EXPECT_EQ(buf[5], 4);
    EXPECT_EQ(buf[6], 5);
    EXPECT_EQ(buf[7], 6);
}

TEST(memory_move, non_overlapping)
{
    lh_byte_t dst[4] = {};
    const lh_byte_t src[] = {7, 6, 5, 4};
    lh_ptr end = lh_memory_move(dst, 4, src, 4);
    EXPECT_EQ(end, static_cast<lh_ptr>(dst + 4));
    EXPECT_EQ(dst[0], 7);
    EXPECT_EQ(dst[3], 4);
}

TEST(memory_set, fills_range)
{
    lh_byte_t block[8];
    lh_ptr end = lh_memory_set(block, 8, 0xCD);
    EXPECT_EQ(end, static_cast<lh_ptr>(block + 8));
    for (lh_usize_t i = 0; i < 8; ++i)
    {
        EXPECT_EQ(block[i], 0xCD);
    }
}

/* 19 words: two unrolled turns of eight and a tail of three; the guard after stays. */
TEST(memory_set_u16, fills_words_and_stops)
{
    lh_u16_t block[20] = {};
    lh_ptr end = lh_memory_set_u16(block, 19, 0xABCD);
    EXPECT_EQ(end, static_cast<lh_ptr>(block + 19));
    for (lh_usize_t i = 0; i < 19; ++i)
    {
        EXPECT_EQ(block[i], 0xABCD);
    }
    EXPECT_EQ(block[19], 0);
    EXPECT_EQ(lh_memory_set_u16(block, 0, 1), static_cast<lh_ptr>(block));
}

TEST(memory_set_u32, fills_words_and_stops)
{
    lh_u32_t block[20] = {};
    lh_ptr end = lh_memory_set_u32(block, 19, 0x12345678U);
    EXPECT_EQ(end, static_cast<lh_ptr>(block + 19));
    for (lh_usize_t i = 0; i < 19; ++i)
    {
        EXPECT_EQ(block[i], 0x12345678U);
    }
    EXPECT_EQ(block[19], 0U);
    EXPECT_EQ(lh_memory_set_u32(block, 0, 1U), static_cast<lh_ptr>(block));
}

TEST(memory_set_pattern, repeats_pattern)
{
    lh_byte_t dst[7] = {};
    const lh_byte_t pat[] = {0xA, 0xB};
    lh_ptr end = lh_memory_set_pattern(dst, 7, pat, 2);
    EXPECT_EQ(end, static_cast<lh_ptr>(dst + 7));
    const lh_byte_t expect[] = {0xA, 0xB, 0xA, 0xB, 0xA, 0xB, 0xA};
    for (lh_usize_t i = 0; i < 7; ++i)
    {
        EXPECT_EQ(dst[i], expect[i]);
    }
}

TEST(memory_set_pattern, matches_reference_for_every_size)
{
    // Pattern sizes 1..9 into destinations 1..100: every doubling step and every
    // partial last chunk, checked byte by byte, with the guard byte after dst
    // untouched.
    for (lh_usize_t m = 1; m <= 9; ++m)
    {
        lh_byte_t pat[9];
        for (lh_usize_t i = 0; i < m; ++i)
        {
            pat[i] = static_cast<lh_byte_t>(0x40 + i);
        }
        for (lh_usize_t n = 1; n <= 100; ++n)
        {
            lh_byte_t dst[101];
            for (auto &c : dst)
            {
                c = 0xEE;
            }
            const lh_ptr end = lh_memory_set_pattern(dst, n, pat, m);
            ASSERT_EQ(end, static_cast<lh_ptr>(dst + n)) << "m=" << m << " n=" << n;
            for (lh_usize_t i = 0; i < n; ++i)
            {
                ASSERT_EQ(dst[i], pat[i % m]) << "m=" << m << " n=" << n << " i=" << i;
            }
            ASSERT_EQ(dst[n], 0xEE) << "m=" << m << " n=" << n;
        }
    }
}

TEST(memory_set_pattern, matches_reference_for_unaligned_offsets)
{
    const lh_usize_t pattern_sizes[] = {1U, 2U, 4U, 8U};
    for (lh_usize_t m : pattern_sizes)
    {
        lh_byte_t pat[8];
        for (lh_usize_t i = 0U; i < m; ++i)
        {
            pat[i] = static_cast<lh_byte_t>(0x80U + i);
        }
        for (lh_usize_t offset = 0U; offset < 8U; ++offset)
        {
            for (lh_usize_t n = 1U; n <= 40U; ++n)
            {
                alignas(16) lh_byte_t raw[64];
                for (auto &c : raw)
                {
                    c = 0xEEU;
                }
                lh_byte_t *dst = raw + offset;
                const lh_ptr end = lh_memory_set_pattern(dst, n, pat, m);
                ASSERT_EQ(end, static_cast<lh_ptr>(dst + n))
                    << "m=" << m << " offset=" << offset << " n=" << n;
                for (lh_usize_t i = 0U; i < n; ++i)
                {
                    ASSERT_EQ(dst[i], pat[i % m])
                        << "m=" << m << " offset=" << offset << " n=" << n << " i=" << i;
                }
                if (offset > 0U)
                {
                    ASSERT_EQ(raw[offset - 1U], 0xEEU);
                }
                ASSERT_EQ(dst[n], 0xEEU);
            }
        }
    }
}

TEST(memory_set_pattern, returns_null_when_dst_size_zero)
{
    lh_byte_t dst[1] = {1};
    const lh_byte_t pat[] = {2};
    const lh_ptr r = lh_memory_set_pattern(dst, 0, pat, 1);
    EXPECT_TRUE(lh_null_eq(r));
    EXPECT_EQ(dst[0], 1);
}

TEST(memory_set_pattern, returns_null_when_src_size_zero)
{
    lh_byte_t dst[4] = {};
    const lh_byte_t pat[] = {1};
    const lh_ptr r = lh_memory_set_pattern(dst, 4, pat, 0);
    EXPECT_TRUE(lh_null_eq(r));
    EXPECT_EQ(dst[0], 0);
}

TEST(memory_compare, compares_only_min_length_when_equal)
{
    const lh_byte_t lhs[] = {1, 2, 3};
    const lh_byte_t rhs[] = {1, 2};
    const lh_ptr d = lh_memory_compare(lhs, 3, rhs, 2);
    EXPECT_TRUE(lh_null_eq(d));
}

TEST(memory_compare, mismatch_within_min_length)
{
    const lh_byte_t lhs[] = {1, 9, 3};
    const lh_byte_t rhs[] = {1, 2, 3};
    const lh_ptr d = lh_memory_compare(lhs, 3, rhs, 3);
    ASSERT_TRUE(lh_null_ne(d));
    EXPECT_EQ(d, static_cast<const lh_ptr>(&lhs[1]));
}

TEST(memory_rcompare, equal_suffix_returns_null)
{
    const lh_byte_t lhs[] = {0, 0, 1, 2, 3, 4};
    const lh_byte_t rhs[] = {1, 2, 3, 4};
    const lh_ptr d = lh_memory_rcompare(lhs, 6, rhs, 4);
    EXPECT_TRUE(lh_null_eq(d));
}

TEST(memory_rcompare, suffix_mismatch_returns_pointer_in_lhs_window)
{
    const lh_byte_t lhs[] = {1, 2, 3, 9};
    const lh_byte_t rhs[] = {1, 2, 3, 4};
    const lh_ptr d = lh_memory_rcompare(lhs, 4, rhs, 4);
    ASSERT_TRUE(lh_null_ne(d));
    EXPECT_EQ(d, static_cast<const lh_ptr>(&lhs[3]));
}

TEST(memory_is_equal_masked, compares_only_the_selected_bits)
{
    const unsigned char bytes[] = {0x55, 0x8B, 0xEC, 0xA1, 0x12, 0x34};
    const unsigned char pattern[] = {0x55, 0x8B, 0xEC, 0xA1, 0x00, 0x00};
    const unsigned char all[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    const unsigned char wild[] = {0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00};
    const unsigned char low[] = {0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x0F};
    EXPECT_FALSE(lh_memory_is_equal_masked(bytes, pattern, all, sizeof bytes));
    EXPECT_TRUE(lh_memory_is_equal_masked(bytes, pattern, wild, sizeof bytes));
    EXPECT_FALSE(lh_memory_is_equal_masked(bytes, pattern, low, sizeof bytes)); /* 0x34 & 0x0F */
    EXPECT_TRUE(lh_memory_is_equal_masked(bytes, pattern, all, 0U));
}

TEST(memory_find_masked, finds_the_first_match_with_wildcards)
{
    const unsigned char hay[] = {0x90, 0x55, 0x8B, 0x01, 0xC3, 0x55, 0x8B, 0x02, 0xC3, 0x55};
    const unsigned char pattern[] = {0x55, 0x8B, 0x00, 0xC3};
    const unsigned char mask[] = {0xFF, 0xFF, 0x00, 0xFF};
    EXPECT_EQ(lh_memory_find_masked(hay, sizeof hay, pattern, mask, sizeof pattern), hay + 1);
    EXPECT_EQ(lh_memory_find_masked(hay + 2, sizeof hay - 2U, pattern, mask, sizeof pattern),
              hay + 5);
    /* A match must lie wholly inside: the last 0x55 starts none. */
    EXPECT_EQ(lh_memory_find_masked(hay + 6, sizeof hay - 6U, pattern, mask, sizeof pattern),
              nullptr);
    EXPECT_EQ(lh_memory_find_masked(hay, 3U, pattern, mask, sizeof pattern), nullptr);
}

TEST(memory_find_masked_death, rejects_an_empty_pattern)
{
    const unsigned char hay[] = {0x01};
    LH_EXPECT_DEATH(lh_memory_find_masked(hay, sizeof hay, hay, hay, 0U));
}

TEST(memory_find, finds_first_occurrence)
{
    const lh_byte_t hay[] = {'a', 'b', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_find(hay, 5, needle, 2);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[0]));
}

TEST(memory_find, finds_second_when_first_differs)
{
    const lh_byte_t hay[] = {'x', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_find(hay, 4, needle, 2);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[1]));
}

TEST(memory_find, not_found_returns_null)
{
    const lh_byte_t hay[] = {1, 2, 3};
    const lh_byte_t needle[] = {9, 9};
    const lh_ptr p = lh_memory_find(hay, 3, needle, 2);
    EXPECT_TRUE(lh_null_eq(p));
}

/* The general (multi-byte needle) path filters candidates on the needle's first
 * byte before the full compare: first-byte hits that are not matches must not
 * end the search, and the earliest real match must win. */
TEST(memory_find, first_byte_repeats_before_match)
{
    const lh_byte_t hay[] = {'a', 'a', 'a', 'a', 'b'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_find(hay, 5, needle, 2);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[3]));
}

TEST(memory_find, first_byte_hits_without_match_returns_null)
{
    const lh_byte_t hay[] = {'a', 'x', 'a', 'y', 'a', 'z'};
    const lh_byte_t needle[] = {'a', 'q'};
    const lh_ptr p = lh_memory_find(hay, 6, needle, 2);
    EXPECT_TRUE(lh_null_eq(p));
}

TEST(memory_find, match_ends_at_haystack_end)
{
    const lh_byte_t hay[] = {'x', 'a', 'b', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b', 'c'};
    const lh_ptr p = lh_memory_find(hay, 6, needle, 3);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[3]));
}

TEST(memory_find, needle_cut_by_haystack_end_returns_null)
{
    const lh_byte_t hay[] = {'x', 'a', 'b'};
    const lh_byte_t needle[] = {'a', 'b', 'c'};
    const lh_ptr p = lh_memory_find(hay, 3, needle, 3);
    EXPECT_TRUE(lh_null_eq(p));
}

TEST(memory_find_step, wide_needle_on_grid)
{
    /* Two-unit needle on a 2-byte grid (rhs_size != step: general path). */
    const lh_byte_t hay[] = {'x', 0, 'a', 0, 'a', 0, 'b', 0};
    const lh_byte_t needle[] = {'a', 0, 'b', 0};
    const lh_ptr p = lh_memory_find_step(hay, 8, needle, 4, 2);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[4]));
}

TEST(memory_find_step, wide_needle_off_grid_is_skipped)
{
    const lh_byte_t hay[] = {'x', 'a', 0, 'b', 0, 'z'};
    const lh_byte_t needle[] = {'a', 0, 'b', 0};
    EXPECT_EQ(lh_memory_find_step(hay, 6, needle, 4, 1), static_cast<const lh_ptr>(&hay[1]));
    EXPECT_TRUE(lh_null_eq(lh_memory_find_step(hay, 6, needle, 4, 2)));
}

TEST(memory_find_step, step_one_matches_memory_find)
{
    const lh_byte_t hay[] = {'x', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr a = lh_memory_find(hay, 4, needle, 2);
    const lh_ptr b = lh_memory_find_step(hay, 4, needle, 2, 1);
    EXPECT_EQ(a, b);
}

TEST(memory_find_step, aligned_step_skips_misaligned_match)
{
    const lh_byte_t hay[] = {'x', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p_byte = lh_memory_find(hay, 4, needle, 2);
    ASSERT_TRUE(lh_null_ne(p_byte));
    EXPECT_EQ(p_byte, static_cast<const lh_ptr>(&hay[1]));

    const lh_ptr p_step = lh_memory_find_step(hay, 4, needle, 2, 2);
    EXPECT_TRUE(lh_null_eq(p_step));
}

TEST(memory_find_step, aligned_step_finds_on_grid)
{
    const lh_byte_t hay[] = {'a', 'b', 'c', 'd'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_find_step(hay, 4, needle, 2, 2);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[0]));
}

TEST(memory_find_step, two_byte_unit_past_scan_block)
{
    lh_byte_t hay[32] = {};
    hay[16] = 0xAB;
    hay[17] = 0xCD;
    const lh_byte_t needle[] = {0xAB, 0xCD};
    const lh_ptr p = lh_memory_find_step(hay, 32, needle, 2, 2);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[16]));
}

TEST(memory_scan, finds_first_byte)
{
    const lh_byte_t hay[] = {'x', 'a', 'b', 0};
    const lh_byte_t needle = 'a';
    const lh_ptr p = lh_memory_scan(hay, &needle, 1);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[1]));
}

TEST(memory_scan, finds_nul_like_c_string_len)
{
    const lh_byte_t hay[] = {'a', 'b', 'c', 0, 'x'};
    const lh_byte_t needle = 0;
    const lh_ptr p = lh_memory_scan(hay, &needle, 1);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[3]));
    EXPECT_EQ(p, lh_memory_find(hay, 4, &needle, 1));
}

TEST(memory_scan_step, two_byte_nul_on_wchar_grid)
{
    const lh_byte_t hay[] = {'a', 0, 'b', 0, 0, 0};
    const lh_byte_t needle[] = {0, 0};
    const lh_ptr p = lh_memory_scan_step(hay, needle, 2, 2);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[4]));
}

TEST(memory_scan_step, two_byte_step_skips_misaligned_nul_pair)
{
    /* Sentinel scan has no haystack length: the on-grid terminator must exist. */
    const lh_byte_t hay[] = {'x', 0, 0, 'y', 0xAB, 0xCD, 0, 0};
    const lh_byte_t needle[] = {0, 0};
    const lh_ptr p_byte = lh_memory_scan(hay, needle, 2);
    ASSERT_TRUE(lh_null_ne(p_byte));
    EXPECT_EQ(p_byte, static_cast<const lh_ptr>(&hay[1]));

    const lh_ptr p_step = lh_memory_scan_step(hay, needle, 2, 2);
    ASSERT_TRUE(lh_null_ne(p_step));
    EXPECT_EQ(p_step, static_cast<const lh_ptr>(&hay[6]));
}

TEST(memory_rfind_step, step_one_matches_memory_rfind)
{
    const lh_byte_t hay[] = {'a', 'b', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr a = lh_memory_rfind(hay, 5, needle, 2);
    const lh_ptr b = lh_memory_rfind_step(hay, 5, needle, 2, 1);
    EXPECT_EQ(a, b);
}

TEST(memory_rfind_step, aligned_step_prefers_last_grid_match)
{
    const lh_byte_t hay[] = {'a', 'b', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_rfind_step(hay, 5, needle, 2, 2);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[2]));
}

TEST(memory_rfind, finds_last_occurrence)
{
    const lh_byte_t hay[] = {'a', 'b', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_rfind(hay, 5, needle, 2);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[2]));
}

TEST(memory_rfind, first_byte_repeats_after_match)
{
    const lh_byte_t hay[] = {'a', 'b', 'a', 'a', 'a'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_rfind(hay, 5, needle, 2);
    ASSERT_TRUE(lh_null_ne(p));
    EXPECT_EQ(p, static_cast<const lh_ptr>(&hay[0]));
}

TEST(memory_rfind, first_byte_hits_without_match_returns_null)
{
    const lh_byte_t hay[] = {'a', 'x', 'a', 'y', 'a'};
    const lh_byte_t needle[] = {'a', 'q'};
    const lh_ptr p = lh_memory_rfind(hay, 5, needle, 2);
    EXPECT_TRUE(lh_null_eq(p));
}

TEST(memory_rfind, not_found_returns_null)
{
    const lh_byte_t hay[] = {1, 2, 3};
    const lh_byte_t needle[] = {9};
    const lh_ptr p = lh_memory_rfind(hay, 3, needle, 1);
    EXPECT_TRUE(lh_null_eq(p));
}

#if LH_TEST_EXPECT_DEATH_ENABLED

TEST(memory_set_pattern_death, null_dst)
{
    const lh_byte_t pat[] = {1};
    LH_EXPECT_DEATH(lh_memory_set_pattern(lh_null, 1, pat, 1));
}

TEST(memory_set_pattern_death, null_src)
{
    lh_byte_t dst[1] = {};
    LH_EXPECT_DEATH(lh_memory_set_pattern(dst, 1, lh_null, 1));
}

TEST(memory_find_death, null_lhs)
{
    const lh_byte_t needle[] = {1};
    LH_EXPECT_DEATH(lh_memory_find(lh_null, 0, needle, 1));
}

TEST(memory_find_death, null_rhs)
{
    const lh_byte_t hay[] = {1};
    LH_EXPECT_DEATH(lh_memory_find(hay, 1, lh_null, 1));
}

TEST(memory_scan_death, null_lhs)
{
    const lh_byte_t needle[] = {1};
    LH_EXPECT_DEATH(lh_memory_scan(lh_null, needle, 1));
}

TEST(memory_scan_death, null_rhs)
{
    const lh_byte_t hay[] = {1};
    LH_EXPECT_DEATH(lh_memory_scan(hay, lh_null, 1));
}

TEST(memory_rfind_death, null_lhs)
{
    const lh_byte_t needle[] = {1};
    LH_EXPECT_DEATH(lh_memory_rfind(lh_null, 0, needle, 1));
}

TEST(memory_rfind_death, null_rhs)
{
    const lh_byte_t hay[] = {1};
    LH_EXPECT_DEATH(lh_memory_rfind(hay, 1, lh_null, 1));
}

#endif /* LH_TEST_EXPECT_DEATH_ENABLED */

TEST(memory_xor, uses_the_smallest_of_three_sizes)
{
    lh_byte_t dst[8] = {};
    const lh_byte_t lhs[] = {1, 2, 3};
    const lh_byte_t rhs[] = {1, 1, 1, 1, 1};
    lh_ptr end = lh_memory_xor(dst, 8, lhs, 3, rhs, 5);
    EXPECT_EQ(end, static_cast<lh_ptr>(dst + 3));
    EXPECT_EQ(dst[0], 0);
    EXPECT_EQ(dst[1], 3);
    EXPECT_EQ(dst[2], 2);
    EXPECT_EQ(dst[3], 0);
}

/* -- Find bricks ------------------------------------------------------------- */

TEST(memory_is_unbounded, only_the_scan_bound)
{
    const unsigned char bytes[4] = {1, 2, 3, 4};
    EXPECT_FALSE(lh_memory_is_unbounded(bytes, sizeof bytes));
    EXPECT_TRUE(lh_memory_is_unbounded(bytes, lh_memory_scan_bound(bytes)));
}

TEST(memory_is_equal, answers_compare_as_yes_or_no)
{
    const unsigned char a[] = {1, 2, 3};
    const unsigned char b[] = {1, 2, 4};
    EXPECT_TRUE(lh_memory_is_equal(a, b, 2));
    EXPECT_FALSE(lh_memory_is_equal(a, b, 3));
    EXPECT_TRUE(lh_memory_is_equal(a, b, 0));
}

TEST(memory_find_byte_by_step, walks_the_grid)
{
    const unsigned char bytes[] = {7, 9, 7, 9, 5, 9};
    EXPECT_EQ(lh_memory_find_byte_by_step(bytes, sizeof bytes, 9, 1), bytes + 1);
    EXPECT_EQ(lh_memory_find_byte_by_step(bytes, sizeof bytes, 5, 2), bytes + 4);
    EXPECT_EQ(lh_memory_find_byte_by_step(bytes, sizeof bytes, 9, 2), nullptr);
}

TEST(memory_find_unit_by_step, matches_whole_units_only)
{
    const unsigned short units[] = {0x0102, 0x0201, 0x0000};
    const unsigned short nul = 0;
    const unsigned short split = 0x0201;
    EXPECT_EQ(lh_memory_find_unit_by_step(units, sizeof units, &nul, sizeof nul), units + 2);
    EXPECT_EQ(lh_memory_find_unit_by_step(units, sizeof units, &split, sizeof split), units + 1);
}

TEST(memory_find_unit, agrees_with_the_unit_walk)
{
    unsigned int units[300];
    for (unsigned int i = 0; i < 300; ++i)
    {
        units[i] = i + 1U;
    }
    for (unsigned int at : {0U, 3U, 17U, 64U, 299U})
    {
        const unsigned int want = at + 1U;
        EXPECT_EQ(lh_memory_find_unit(units, sizeof units, &want, sizeof want),
                  lh_memory_find_unit_by_step(units, sizeof units, &want, sizeof want))
            << at;
        EXPECT_EQ(lh_memory_find_unit(units, sizeof units, &want, sizeof want), units + at);
    }
    const unsigned int missing = 1000U;
    EXPECT_EQ(lh_memory_find_unit(units, sizeof units, &missing, sizeof missing), nullptr);
}

TEST(memory_find_needle_by_step, compares_only_where_the_first_byte_matches)
{
    const char text[] = "abcabdabe";
    EXPECT_EQ(lh_memory_find_needle_by_step(text, 9, "abd", 3, 1), text + 3);
    EXPECT_EQ(lh_memory_find_needle_by_step(text, 9, "abe", 3, 3), text + 6);
    EXPECT_EQ(lh_memory_find_needle_by_step(text, 9, "abd", 3, 2), nullptr);
}

TEST(memory_find_unit, skips_hits_off_the_unit_grid)
{
    /* 0x0201 appears at byte offset 1, straddling two units, before its real place. */
    const unsigned short units[] = {0x0100, 0x0002, 0x0201};
    const unsigned short want = 0x0201;
    EXPECT_EQ(lh_memory_find_unit(units, sizeof units, &want, sizeof want), units + 2);
}

TEST(memory_get_last_step_offset, rounds_down_to_the_grid)
{
    EXPECT_EQ(lh_memory_get_last_step_offset(10, 2, 1), 8u);
    EXPECT_EQ(lh_memory_get_last_step_offset(10, 2, 4), 8u);
    EXPECT_EQ(lh_memory_get_last_step_offset(10, 3, 3), 6u);
}

TEST(memory_rfind_needle_by_step, walks_back_on_the_grid)
{
    const char text[] = "abcabdabd";
    EXPECT_EQ(lh_memory_rfind_needle_by_step(text, 9, "abd", 3, 1), text + 6);
    EXPECT_EQ(lh_memory_rfind_needle_by_step(text, 9, "abc", 3, 3), text);
    EXPECT_EQ(lh_memory_rfind_needle_by_step(text, 9, "abd", 3, 2), text + 6);
    EXPECT_EQ(lh_memory_rfind_needle_by_step(text, 2, "abd", 3, 1), nullptr);
}

/* A sentinel scan must not read past its match: under AddressSanitizer an exact
   heap block catches any word or block read beyond the sentinel. */
TEST(memory_scan, reads_nothing_past_the_sentinel)
{
    for (std::size_t size = 1; size < 80; ++size)
    {
        unsigned char *block = static_cast<unsigned char *>(std::malloc(size));
        ASSERT_NE(block, nullptr);
        std::memset(block, 'x', size);
        block[size - 1] = 0;
        const unsigned char nul = 0;
        EXPECT_EQ(lh_memory_scan(block, &nul, 1), block + size - 1) << size;
        std::free(block);
    }
}

} // namespace
