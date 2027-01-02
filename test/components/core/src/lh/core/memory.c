#include <stdlib.h>
#include <string.h>

#include <lh/core/memory.h>
#include <lh/core/util/memory.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
memory_copy_destination_smaller_truncates(lh_test_t *test)
{
    lh_byte_t dst[2] = {0};
    const lh_byte_t src[] = {1, 2, 3, 4};
    lh_ptr end = lh_memory_copy(dst, 2, src, 4);
    lh_test_check_eq(test, end, (lh_ptr)(dst + 2));
    lh_test_check_eq(test, dst[0], 1);
    lh_test_check_eq(test, dst[1], 2);
}

lh_void
memory_copy_source_smaller_copies_only_source_length(lh_test_t *test)
{
    lh_byte_t dst[8] = {0};
    const lh_byte_t src[] = {9, 8};
    lh_ptr end = lh_memory_copy(dst, 8, src, 2);
    lh_test_check_eq(test, end, (lh_ptr)(dst + 2));
    lh_test_check_eq(test, dst[0], 9);
    lh_test_check_eq(test, dst[1], 8);
    lh_test_check_eq(test, dst[2], 0);
}

lh_void
memory_copy_rev_min_length_and_reversed_in_destination(lh_test_t *test)
{
    lh_byte_t dst[8] = {0};
    const lh_byte_t src[] = {1, 2, 3, 4};
    lh_ptr end = lh_memory_copy_rev(dst, 3, src, 4);
    lh_test_check_eq(test, end, (lh_ptr)(dst + 3));
    lh_test_check_eq(test, dst[0], 3);
    lh_test_check_eq(test, dst[1], 2);
    lh_test_check_eq(test, dst[2], 1);
    lh_test_check_eq(test, dst[3], 0);
}

lh_void
memory_rcopy_overlapping_backward_copy_respects_min_size(lh_test_t *test)
{
    lh_byte_t v[] = {1, 2, 3, 4, 5};
    lh_ptr r = lh_memory_rcopy(v + 1, 4, v, 5);
    lh_test_check_eq(test, r, (lh_ptr)(v + 1));
    lh_test_check_eq(test, v[0], 1);
    lh_test_check_eq(test, v[1], 1);
    lh_test_check_eq(test, v[2], 2);
    lh_test_check_eq(test, v[3], 3);
    lh_test_check_eq(test, v[4], 4);
}

lh_void
memory_move_forward_overlap_with_bounded_length(lh_test_t *test)
{
    lh_byte_t buf[] = {1, 2, 3, 4, 5, 6, 7, 8};
    lh_ptr end = lh_memory_move(buf + 2, 6, buf, 8);
    lh_test_check_eq(test, end, (lh_ptr)(buf + 8));
    lh_test_check_eq(test, buf[0], 1);
    lh_test_check_eq(test, buf[1], 2);
    lh_test_check_eq(test, buf[2], 1);
    lh_test_check_eq(test, buf[3], 2);
    lh_test_check_eq(test, buf[4], 3);
    lh_test_check_eq(test, buf[5], 4);
    lh_test_check_eq(test, buf[6], 5);
    lh_test_check_eq(test, buf[7], 6);
}

lh_void
memory_move_non_overlapping(lh_test_t *test)
{
    lh_byte_t dst[4] = {0};
    const lh_byte_t src[] = {7, 6, 5, 4};
    lh_ptr end = lh_memory_move(dst, 4, src, 4);
    lh_test_check_eq(test, end, (lh_ptr)(dst + 4));
    lh_test_check_eq(test, dst[0], 7);
    lh_test_check_eq(test, dst[3], 4);
}

lh_void
memory_set_fills_range(lh_test_t *test)
{
    lh_byte_t block[8];
    lh_ptr end = lh_memory_set(block, 8, 0xCD);
    lh_test_check_eq(test, end, (lh_ptr)(block + 8));
    for (lh_usize_t i = 0; i < 8; ++i)
    {
        lh_test_check_eq(test, block[i], 0xCD);
    }
}

/* 19 words: two unrolled turns of eight and a tail of three; the guard after stays. */
lh_void
memory_set_u16_fills_words_and_stops(lh_test_t *test)
{
    lh_u16_t block[20] = {0};
    lh_ptr end = lh_memory_set_u16(block, 19, 0xABCD);
    lh_test_check_eq(test, end, (lh_ptr)(block + 19));
    for (lh_usize_t i = 0; i < 19; ++i)
    {
        lh_test_check_eq(test, block[i], 0xABCD);
    }
    lh_test_check_eq(test, block[19], 0);
    lh_test_check_eq(test, lh_memory_set_u16(block, 0, 1), (lh_ptr)block);
}

lh_void
memory_set_u32_fills_words_and_stops(lh_test_t *test)
{
    lh_u32_t block[20] = {0};
    lh_ptr end = lh_memory_set_u32(block, 19, 0x12345678U);
    lh_test_check_eq(test, end, (lh_ptr)(block + 19));
    for (lh_usize_t i = 0; i < 19; ++i)
    {
        lh_test_check_eq(test, block[i], 0x12345678U);
    }
    lh_test_check_eq(test, block[19], 0U);
    lh_test_check_eq(test, lh_memory_set_u32(block, 0, 1U), (lh_ptr)block);
}

lh_void
memory_set_pattern_repeats_pattern(lh_test_t *test)
{
    lh_byte_t dst[7] = {0};
    const lh_byte_t pat[] = {0xA, 0xB};
    lh_ptr end = lh_memory_set_pattern(dst, 7, pat, 2);
    lh_test_check_eq(test, end, (lh_ptr)(dst + 7));
    const lh_byte_t expect[] = {0xA, 0xB, 0xA, 0xB, 0xA, 0xB, 0xA};
    for (lh_usize_t i = 0; i < 7; ++i)
    {
        lh_test_check_eq(test, dst[i], expect[i]);
    }
}

lh_void
memory_set_pattern_matches_reference_for_every_size(lh_test_t *test)
{
    // Pattern sizes 1..9 into destinations 1..100: every doubling step and every
    // partial last chunk, checked byte by byte, with the guard byte after dst
    // untouched.
    for (lh_usize_t m = 1; m <= 9; ++m)
    {
        lh_byte_t pat[9];
        for (lh_usize_t i = 0; i < m; ++i)
        {
            pat[i] = (lh_byte_t)(0x40 + i);
        }
        for (lh_usize_t n = 1; n <= 100; ++n)
        {
            lh_byte_t dst[101];
            for (lh_usize_t i = 0; i < sizeof(dst) / sizeof(dst[0]); ++i)
            {
                dst[i] = 0xEE;
            }
            const lh_ptr end = lh_memory_set_pattern(dst, n, pat, m);
            lh_test_at(test, m);
            lh_test_at(test, n);
            lh_test_require_eq(test, end, (lh_ptr)(dst + n));
            for (lh_usize_t i = 0; i < n; ++i)
            {
                lh_test_at(test, n);
                lh_test_at(test, i);
                lh_test_require_eq(test, dst[i], pat[i % m]);
            }
            lh_test_at(test, n);
            lh_test_require_eq(test, dst[n], 0xEE);
        }
    }
}

lh_void
memory_set_pattern_matches_reference_for_unaligned_offsets(lh_test_t *test)
{
    const lh_usize_t pattern_sizes[] = {1U, 2U, 4U, 8U};
    for (lh_usize_t i_m = 0; i_m < sizeof(pattern_sizes) / sizeof(pattern_sizes[0]); ++i_m)
    {
        const lh_usize_t m = pattern_sizes[i_m];

        lh_byte_t pat[8];
        for (lh_usize_t i = 0U; i < m; ++i)
        {
            pat[i] = (lh_byte_t)(0x80U + i);
        }
        for (lh_usize_t offset = 0U; offset < 8U; ++offset)
        {
            for (lh_usize_t n = 1U; n <= 40U; ++n)
            {
                _Alignas(16) lh_byte_t raw[64];
                for (lh_usize_t i = 0; i < sizeof(raw) / sizeof(raw[0]); ++i)
                {
                    raw[i] = 0xEEU;
                }
                lh_byte_t *dst = raw + offset;
                const lh_ptr end = lh_memory_set_pattern(dst, n, pat, m);
                lh_test_at(test, m);
                lh_test_at(test, offset);
                lh_test_at(test, n);
                lh_test_require_eq(test, end, (lh_ptr)(dst + n));
                for (lh_usize_t i = 0U; i < n; ++i)
                {
                    lh_test_at(test, n);
                    lh_test_at(test, i);
                    lh_test_require_eq(test, dst[i], pat[i % m]);
                }
                if (offset > 0U)
                {
                    lh_test_require_eq(test, raw[offset - 1U], 0xEEU);
                }
                lh_test_require_eq(test, dst[n], 0xEEU);
            }
        }
    }
}

lh_void
memory_set_pattern_returns_null_when_dst_size_zero(lh_test_t *test)
{
    lh_byte_t dst[1] = {1};
    const lh_byte_t pat[] = {2};
    const lh_ptr r = lh_memory_set_pattern(dst, 0, pat, 1);
    lh_test_check(test, lh_null_eq(r));
    lh_test_check_eq(test, dst[0], 1);
}

lh_void
memory_set_pattern_returns_null_when_src_size_zero(lh_test_t *test)
{
    lh_byte_t dst[4] = {0};
    const lh_byte_t pat[] = {1};
    const lh_ptr r = lh_memory_set_pattern(dst, 4, pat, 0);
    lh_test_check(test, lh_null_eq(r));
    lh_test_check_eq(test, dst[0], 0);
}

lh_void
memory_compare_compares_only_min_length_when_equal(lh_test_t *test)
{
    const lh_byte_t lhs[] = {1, 2, 3};
    const lh_byte_t rhs[] = {1, 2};
    const lh_ptr d = lh_memory_compare(lhs, 3, rhs, 2);
    lh_test_check(test, lh_null_eq(d));
}

lh_void
memory_compare_mismatch_within_min_length(lh_test_t *test)
{
    const lh_byte_t lhs[] = {1, 9, 3};
    const lh_byte_t rhs[] = {1, 2, 3};
    const lh_ptr d = lh_memory_compare(lhs, 3, rhs, 3);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&lhs[1]);
}

lh_void
memory_rcompare_equal_suffix_returns_null(lh_test_t *test)
{
    const lh_byte_t lhs[] = {0, 0, 1, 2, 3, 4};
    const lh_byte_t rhs[] = {1, 2, 3, 4};
    const lh_ptr d = lh_memory_rcompare(lhs, 6, rhs, 4);
    lh_test_check(test, lh_null_eq(d));
}

lh_void
memory_rcompare_suffix_mismatch_returns_pointer_in_lhs_window(lh_test_t *test)
{
    const lh_byte_t lhs[] = {1, 2, 3, 9};
    const lh_byte_t rhs[] = {1, 2, 3, 4};
    const lh_ptr d = lh_memory_rcompare(lhs, 4, rhs, 4);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&lhs[3]);
}

lh_void
memory_is_equal_masked_compares_only_the_selected_bits(lh_test_t *test)
{
    const unsigned char bytes[] = {0x55, 0x8B, 0xEC, 0xA1, 0x12, 0x34};
    const unsigned char pattern[] = {0x55, 0x8B, 0xEC, 0xA1, 0x00, 0x00};
    const unsigned char all[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    const unsigned char wild[] = {0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00};
    const unsigned char low[] = {0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x0F};
    lh_test_check(test, !lh_memory_is_equal_masked(bytes, pattern, all, sizeof bytes));
    lh_test_check(test, lh_memory_is_equal_masked(bytes, pattern, wild, sizeof bytes));
    lh_test_check(test,
                  !lh_memory_is_equal_masked(bytes, pattern, low, sizeof bytes)); /* 0x34 & 0x0F */
    lh_test_check(test, lh_memory_is_equal_masked(bytes, pattern, all, 0U));
}

lh_void
memory_find_masked_finds_the_first_match_with_wildcards(lh_test_t *test)
{
    const unsigned char hay[] = {0x90, 0x55, 0x8B, 0x01, 0xC3, 0x55, 0x8B, 0x02, 0xC3, 0x55};
    const unsigned char pattern[] = {0x55, 0x8B, 0x00, 0xC3};
    const unsigned char mask[] = {0xFF, 0xFF, 0x00, 0xFF};
    lh_test_check_eq(test, lh_memory_find_masked(hay, sizeof hay, pattern, mask, sizeof pattern),
                     hay + 1);
    lh_test_check_eq(test,
                     lh_memory_find_masked(hay + 2, sizeof hay - 2U, pattern, mask, sizeof pattern),
                     hay + 5);
    /* A match must lie wholly inside: the last 0x55 starts none. */
    lh_test_check_eq(test,
                     lh_memory_find_masked(hay + 6, sizeof hay - 6U, pattern, mask, sizeof pattern),
                     lh_null);
    lh_test_check_eq(test, lh_memory_find_masked(hay, 3U, pattern, mask, sizeof pattern), lh_null);
}

lh_void
memory_find_masked_death_rejects_an_empty_pattern(lh_test_t *test)
{
    const unsigned char hay[] = {0x01};
    lh_test_check_death_of_assert(test, lh_memory_find_masked(hay, sizeof hay, hay, hay, 0U));
}

lh_void
memory_find_finds_first_occurrence(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'b', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_find(hay, 5, needle, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[0]);
}

lh_void
memory_find_finds_second_when_first_differs(lh_test_t *test)
{
    const lh_byte_t hay[] = {'x', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_find(hay, 4, needle, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[1]);
}

lh_void
memory_find_not_found_returns_null(lh_test_t *test)
{
    const lh_byte_t hay[] = {1, 2, 3};
    const lh_byte_t needle[] = {9, 9};
    const lh_ptr p = lh_memory_find(hay, 3, needle, 2);
    lh_test_check(test, lh_null_eq(p));
}

/* The general (multi-byte needle) path filters candidates on the needle's first
 * byte before the full compare: first-byte hits that are not matches must not
 * end the search, and the earliest real match must win. */
lh_void
memory_find_first_byte_repeats_before_match(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'a', 'a', 'a', 'b'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_find(hay, 5, needle, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[3]);
}

lh_void
memory_find_first_byte_hits_without_match_returns_null(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'x', 'a', 'y', 'a', 'z'};
    const lh_byte_t needle[] = {'a', 'q'};
    const lh_ptr p = lh_memory_find(hay, 6, needle, 2);
    lh_test_check(test, lh_null_eq(p));
}

lh_void
memory_find_match_ends_at_haystack_end(lh_test_t *test)
{
    const lh_byte_t hay[] = {'x', 'a', 'b', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b', 'c'};
    const lh_ptr p = lh_memory_find(hay, 6, needle, 3);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[3]);
}

lh_void
memory_find_needle_cut_by_haystack_end_returns_null(lh_test_t *test)
{
    const lh_byte_t hay[] = {'x', 'a', 'b'};
    const lh_byte_t needle[] = {'a', 'b', 'c'};
    const lh_ptr p = lh_memory_find(hay, 3, needle, 3);
    lh_test_check(test, lh_null_eq(p));
}

lh_void
memory_find_step_wide_needle_on_grid(lh_test_t *test)
{
    /* Two-unit needle on a 2-byte grid (rhs_size != step: general path). */
    const lh_byte_t hay[] = {'x', 0, 'a', 0, 'a', 0, 'b', 0};
    const lh_byte_t needle[] = {'a', 0, 'b', 0};
    const lh_ptr p = lh_memory_find_step(hay, 8, needle, 4, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[4]);
}

lh_void
memory_find_step_wide_needle_off_grid_is_skipped(lh_test_t *test)
{
    const lh_byte_t hay[] = {'x', 'a', 0, 'b', 0, 'z'};
    const lh_byte_t needle[] = {'a', 0, 'b', 0};
    lh_test_check_eq(test, lh_memory_find_step(hay, 6, needle, 4, 1), (const lh_ptr)&hay[1]);
    lh_test_check(test, lh_null_eq(lh_memory_find_step(hay, 6, needle, 4, 2)));
}

lh_void
memory_find_step_step_one_matches_memory_find(lh_test_t *test)
{
    const lh_byte_t hay[] = {'x', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr a = lh_memory_find(hay, 4, needle, 2);
    const lh_ptr b = lh_memory_find_step(hay, 4, needle, 2, 1);
    lh_test_check_eq(test, a, b);
}

lh_void
memory_find_step_aligned_step_skips_misaligned_match(lh_test_t *test)
{
    const lh_byte_t hay[] = {'x', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p_byte = lh_memory_find(hay, 4, needle, 2);
    lh_test_require(test, lh_null_ne(p_byte));
    lh_test_check_eq(test, p_byte, (const lh_ptr)&hay[1]);

    const lh_ptr p_step = lh_memory_find_step(hay, 4, needle, 2, 2);
    lh_test_check(test, lh_null_eq(p_step));
}

lh_void
memory_find_step_aligned_step_finds_on_grid(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'b', 'c', 'd'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_find_step(hay, 4, needle, 2, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[0]);
}

lh_void
memory_find_step_two_byte_unit_past_scan_block(lh_test_t *test)
{
    lh_byte_t hay[32] = {0};
    hay[16] = 0xAB;
    hay[17] = 0xCD;
    const lh_byte_t needle[] = {0xAB, 0xCD};
    const lh_ptr p = lh_memory_find_step(hay, 32, needle, 2, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[16]);
}

lh_void
memory_scan_finds_first_byte(lh_test_t *test)
{
    const lh_byte_t hay[] = {'x', 'a', 'b', 0};
    const lh_byte_t needle = 'a';
    const lh_ptr p = lh_memory_scan(hay, &needle, 1);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[1]);
}

lh_void
memory_scan_finds_nul_like_c_string_len(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'b', 'c', 0, 'x'};
    const lh_byte_t needle = 0;
    const lh_ptr p = lh_memory_scan(hay, &needle, 1);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[3]);
    lh_test_check_eq(test, p, lh_memory_find(hay, 4, &needle, 1));
}

lh_void
memory_scan_step_two_byte_nul_on_wchar_grid(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 0, 'b', 0, 0, 0};
    const lh_byte_t needle[] = {0, 0};
    const lh_ptr p = lh_memory_scan_step(hay, needle, 2, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[4]);
}

lh_void
memory_scan_step_two_byte_step_skips_misaligned_nul_pair(lh_test_t *test)
{
    /* Sentinel scan has no haystack length: the on-grid terminator must exist. */
    const lh_byte_t hay[] = {'x', 0, 0, 'y', 0xAB, 0xCD, 0, 0};
    const lh_byte_t needle[] = {0, 0};
    const lh_ptr p_byte = lh_memory_scan(hay, needle, 2);
    lh_test_require(test, lh_null_ne(p_byte));
    lh_test_check_eq(test, p_byte, (const lh_ptr)&hay[1]);

    const lh_ptr p_step = lh_memory_scan_step(hay, needle, 2, 2);
    lh_test_require(test, lh_null_ne(p_step));
    lh_test_check_eq(test, p_step, (const lh_ptr)&hay[6]);
}

lh_void
memory_rfind_step_step_one_matches_memory_rfind(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'b', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr a = lh_memory_rfind(hay, 5, needle, 2);
    const lh_ptr b = lh_memory_rfind_step(hay, 5, needle, 2, 1);
    lh_test_check_eq(test, a, b);
}

lh_void
memory_rfind_step_aligned_step_prefers_last_grid_match(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'b', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_rfind_step(hay, 5, needle, 2, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[2]);
}

lh_void
memory_rfind_finds_last_occurrence(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'b', 'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_rfind(hay, 5, needle, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[2]);
}

lh_void
memory_rfind_first_byte_repeats_after_match(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'b', 'a', 'a', 'a'};
    const lh_byte_t needle[] = {'a', 'b'};
    const lh_ptr p = lh_memory_rfind(hay, 5, needle, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, (const lh_ptr)&hay[0]);
}

lh_void
memory_rfind_first_byte_hits_without_match_returns_null(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'x', 'a', 'y', 'a'};
    const lh_byte_t needle[] = {'a', 'q'};
    const lh_ptr p = lh_memory_rfind(hay, 5, needle, 2);
    lh_test_check(test, lh_null_eq(p));
}

lh_void
memory_rfind_not_found_returns_null(lh_test_t *test)
{
    const lh_byte_t hay[] = {1, 2, 3};
    const lh_byte_t needle[] = {9};
    const lh_ptr p = lh_memory_rfind(hay, 3, needle, 1);
    lh_test_check(test, lh_null_eq(p));
}

lh_void
memory_set_pattern_death_null_dst(lh_test_t *test)
{
    const lh_byte_t pat[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_set_pattern(lh_null, 1, pat, 1));
}

lh_void
memory_set_pattern_death_null_src(lh_test_t *test)
{
    lh_byte_t dst[1] = {0};
    lh_test_check_death_of_assert(test, lh_memory_set_pattern(dst, 1, lh_null, 1));
}

lh_void
memory_find_death_null_lhs(lh_test_t *test)
{
    const lh_byte_t needle[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_find(lh_null, 0, needle, 1));
}

lh_void
memory_find_death_null_rhs(lh_test_t *test)
{
    const lh_byte_t hay[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_find(hay, 1, lh_null, 1));
}

lh_void
memory_scan_death_null_lhs(lh_test_t *test)
{
    const lh_byte_t needle[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_scan(lh_null, needle, 1));
}

lh_void
memory_scan_death_null_rhs(lh_test_t *test)
{
    const lh_byte_t hay[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_scan(hay, lh_null, 1));
}

lh_void
memory_rfind_death_null_lhs(lh_test_t *test)
{
    const lh_byte_t needle[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_rfind(lh_null, 0, needle, 1));
}

lh_void
memory_rfind_death_null_rhs(lh_test_t *test)
{
    const lh_byte_t hay[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_rfind(hay, 1, lh_null, 1));
}

lh_void
memory_xor_uses_the_smallest_of_three_sizes(lh_test_t *test)
{
    lh_byte_t dst[8] = {0};
    const lh_byte_t lhs[] = {1, 2, 3};
    const lh_byte_t rhs[] = {1, 1, 1, 1, 1};
    lh_ptr end = lh_memory_xor(dst, 8, lhs, 3, rhs, 5);
    lh_test_check_eq(test, end, (lh_ptr)(dst + 3));
    lh_test_check_eq(test, dst[0], 0);
    lh_test_check_eq(test, dst[1], 3);
    lh_test_check_eq(test, dst[2], 2);
    lh_test_check_eq(test, dst[3], 0);
}

/* -- Find bricks ------------------------------------------------------------- */

lh_void
memory_is_unbounded_only_the_scan_bound(lh_test_t *test)
{
    const unsigned char bytes[4] = {1, 2, 3, 4};
    lh_test_check(test, !lh_memory_is_unbounded(bytes, sizeof bytes));
    lh_test_check(test, lh_memory_is_unbounded(bytes, lh_memory_scan_bound(bytes)));
}

lh_void
memory_is_equal_answers_compare_as_yes_or_no(lh_test_t *test)
{
    const unsigned char a[] = {1, 2, 3};
    const unsigned char b[] = {1, 2, 4};
    lh_test_check(test, lh_memory_is_equal(a, b, 2));
    lh_test_check(test, !lh_memory_is_equal(a, b, 3));
    lh_test_check(test, lh_memory_is_equal(a, b, 0));
}

lh_void
memory_find_byte_by_step_walks_the_grid(lh_test_t *test)
{
    const unsigned char bytes[] = {7, 9, 7, 9, 5, 9};
    lh_test_check_eq(test, lh_memory_find_byte_by_step(bytes, sizeof bytes, 9, 1), bytes + 1);
    lh_test_check_eq(test, lh_memory_find_byte_by_step(bytes, sizeof bytes, 5, 2), bytes + 4);
    lh_test_check_eq(test, lh_memory_find_byte_by_step(bytes, sizeof bytes, 9, 2), lh_null);
}

lh_void
memory_find_unit_by_step_matches_whole_units_only(lh_test_t *test)
{
    const unsigned short units[] = {0x0102, 0x0201, 0x0000};
    const unsigned short nul = 0;
    const unsigned short split = 0x0201;
    lh_test_check_eq(test, lh_memory_find_unit_by_step(units, sizeof units, &nul, sizeof nul),
                     units + 2);
    lh_test_check_eq(test, lh_memory_find_unit_by_step(units, sizeof units, &split, sizeof split),
                     units + 1);
}

lh_void
memory_find_unit_agrees_with_the_unit_walk(lh_test_t *test)
{
    unsigned int units[300];
    for (unsigned int i = 0; i < 300; ++i)
    {
        units[i] = i + 1U;
    }
    const unsigned int ats[] = {0U, 3U, 17U, 64U, 299U};

    for (lh_usize_t i_at = 0; i_at < sizeof(ats) / sizeof(ats[0]); ++i_at)
    {
        const unsigned int at = ats[i_at];

        const unsigned int want = at + 1U;
        lh_test_at(test, at);
        lh_test_check_eq(test, lh_memory_find_unit(units, sizeof units, &want, sizeof want),
                         lh_memory_find_unit_by_step(units, sizeof units, &want, sizeof want));
        lh_test_check_eq(test, lh_memory_find_unit(units, sizeof units, &want, sizeof want),
                         units + at);
    }
    const unsigned int missing = 1000U;
    lh_test_check_eq(test, lh_memory_find_unit(units, sizeof units, &missing, sizeof missing),
                     lh_null);
}

lh_void
memory_find_needle_by_step_compares_only_where_the_first_byte_matches(lh_test_t *test)
{
    const char text[] = "abcabdabe";
    lh_test_check_eq(test, lh_memory_find_needle_by_step(text, 9, "abd", 3, 1), text + 3);
    lh_test_check_eq(test, lh_memory_find_needle_by_step(text, 9, "abe", 3, 3), text + 6);
    lh_test_check_eq(test, lh_memory_find_needle_by_step(text, 9, "abd", 3, 2), lh_null);
}

lh_void
memory_find_unit_skips_hits_off_the_unit_grid(lh_test_t *test)
{
    /* 0x0201 appears at byte offset 1, straddling two units, before its real place. */
    const unsigned short units[] = {0x0100, 0x0002, 0x0201};
    const unsigned short want = 0x0201;
    lh_test_check_eq(test, lh_memory_find_unit(units, sizeof units, &want, sizeof want), units + 2);
}

lh_void
memory_get_last_step_offset_rounds_down_to_the_grid(lh_test_t *test)
{
    lh_test_check_eq(test, lh_memory_get_last_step_offset(10, 2, 1), 8u);
    lh_test_check_eq(test, lh_memory_get_last_step_offset(10, 2, 4), 8u);
    lh_test_check_eq(test, lh_memory_get_last_step_offset(10, 3, 3), 6u);
}

lh_void
memory_rfind_needle_by_step_walks_back_on_the_grid(lh_test_t *test)
{
    const char text[] = "abcabdabd";
    lh_test_check_eq(test, lh_memory_rfind_needle_by_step(text, 9, "abd", 3, 1), text + 6);
    lh_test_check_eq(test, lh_memory_rfind_needle_by_step(text, 9, "abc", 3, 3), text);
    lh_test_check_eq(test, lh_memory_rfind_needle_by_step(text, 9, "abd", 3, 2), text + 6);
    lh_test_check_eq(test, lh_memory_rfind_needle_by_step(text, 2, "abd", 3, 1), lh_null);
}

/* A sentinel scan must not read past its match: under AddressSanitizer an exact
   heap block catches any word or block read beyond the sentinel. */
lh_void
memory_scan_reads_nothing_past_the_sentinel(lh_test_t *test)
{
    for (size_t size = 1; size < 80; ++size)
    {
        unsigned char *block = (unsigned char *)(malloc(size));
        lh_test_require_ne(test, block, lh_null);
        memset(block, 'x', size);
        block[size - 1] = 0;
        const unsigned char nul = 0;
        lh_test_at(test, size);
        lh_test_check_eq(test, lh_memory_scan(block, &nul, 1), block + size - 1);
        free(block);
    }
}

lh_void
memory_find_grid_overlapping_candidates(lh_test_t *test)
{
    const lh_byte_t hay[] = {0, 7, 7, 7, 7, 7, 7, 0};
    const lh_byte_t needle[] = {7, 7, 7};
    lh_test_check_eq(test, lh_memory_find_step(hay, sizeof(hay), needle, sizeof(needle), 2),
                     (const lh_ptr)(hay + 2));
    lh_test_check_eq(test, lh_memory_rfind_step(hay, sizeof(hay), needle, sizeof(needle), 3),
                     (const lh_ptr)(hay + 3));
    lh_test_check_eq(test, lh_memory_find_grid(hay, sizeof(hay), needle, sizeof(needle), 99),
                     lh_null);
    lh_test_check_eq(test, lh_memory_rfind_grid(hay, sizeof(hay), needle, sizeof(needle), 99),
                     lh_null);
}

lh_void
memory_find_repeat_skips_short_runs_and_handles_empty(lh_test_t *test)
{
    const lh_byte_t hay[] = {7, 7, 0, 7, 0, 7, 7, 7};
    lh_test_check_eq(test, lh_memory_find_repeat(hay, sizeof(hay), 7, 0), (const lh_ptr)hay);
    lh_test_check_eq(test, lh_memory_find_repeat(hay, sizeof(hay), 7, 1), (const lh_ptr)hay);
    lh_test_check_eq(test, lh_memory_find_repeat(hay, sizeof(hay), 7, 3), (const lh_ptr)(hay + 5));
    lh_test_check_eq(test, lh_memory_find_repeat(hay, sizeof(hay), 7, 4), lh_null);
    lh_test_check_eq(test, lh_memory_find_repeat(hay, 7, 7, 3), lh_null);
    lh_test_check_eq(test, lh_memory_find_repeat(hay, 1, 7, 2), lh_null);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_copy, destination_smaller_truncates),
    lh_test_entry_of(memory_copy, source_smaller_copies_only_source_length),
    lh_test_entry_of(memory_copy_rev, min_length_and_reversed_in_destination),
    lh_test_entry_of(memory_rcopy, overlapping_backward_copy_respects_min_size),
    lh_test_entry_of(memory_move, forward_overlap_with_bounded_length),
    lh_test_entry_of(memory_move, non_overlapping),
    lh_test_entry_of(memory_set, fills_range),
    lh_test_entry_of(memory_set_u16, fills_words_and_stops),
    lh_test_entry_of(memory_set_u32, fills_words_and_stops),
    lh_test_entry_of(memory_set_pattern, repeats_pattern),
    lh_test_entry_of(memory_set_pattern, matches_reference_for_every_size),
    lh_test_entry_of(memory_set_pattern, matches_reference_for_unaligned_offsets),
    lh_test_entry_of(memory_set_pattern, returns_null_when_dst_size_zero),
    lh_test_entry_of(memory_set_pattern, returns_null_when_src_size_zero),
    lh_test_entry_of(memory_compare, compares_only_min_length_when_equal),
    lh_test_entry_of(memory_compare, mismatch_within_min_length),
    lh_test_entry_of(memory_rcompare, equal_suffix_returns_null),
    lh_test_entry_of(memory_rcompare, suffix_mismatch_returns_pointer_in_lhs_window),
    lh_test_entry_of(memory_is_equal_masked, compares_only_the_selected_bits),
    lh_test_entry_of(memory_find_masked, finds_the_first_match_with_wildcards),
    lh_test_entry_of(memory_find_masked_death, rejects_an_empty_pattern),
    lh_test_entry_of(memory_find, finds_first_occurrence),
    lh_test_entry_of(memory_find, finds_second_when_first_differs),
    lh_test_entry_of(memory_find, not_found_returns_null),
    lh_test_entry_of(memory_find, first_byte_repeats_before_match),
    lh_test_entry_of(memory_find, first_byte_hits_without_match_returns_null),
    lh_test_entry_of(memory_find, match_ends_at_haystack_end),
    lh_test_entry_of(memory_find, needle_cut_by_haystack_end_returns_null),
    lh_test_entry_of(memory_find_step, wide_needle_on_grid),
    lh_test_entry_of(memory_find_grid, overlapping_candidates),
    lh_test_entry_of(memory_find_repeat, skips_short_runs_and_handles_empty),
    lh_test_entry_of(memory_find_step, wide_needle_off_grid_is_skipped),
    lh_test_entry_of(memory_find_step, step_one_matches_memory_find),
    lh_test_entry_of(memory_find_step, aligned_step_skips_misaligned_match),
    lh_test_entry_of(memory_find_step, aligned_step_finds_on_grid),
    lh_test_entry_of(memory_find_step, two_byte_unit_past_scan_block),
    lh_test_entry_of(memory_scan, finds_first_byte),
    lh_test_entry_of(memory_scan, finds_nul_like_c_string_len),
    lh_test_entry_of(memory_scan_step, two_byte_nul_on_wchar_grid),
    lh_test_entry_of(memory_scan_step, two_byte_step_skips_misaligned_nul_pair),
    lh_test_entry_of(memory_rfind_step, step_one_matches_memory_rfind),
    lh_test_entry_of(memory_rfind_step, aligned_step_prefers_last_grid_match),
    lh_test_entry_of(memory_rfind, finds_last_occurrence),
    lh_test_entry_of(memory_rfind, first_byte_repeats_after_match),
    lh_test_entry_of(memory_rfind, first_byte_hits_without_match_returns_null),
    lh_test_entry_of(memory_rfind, not_found_returns_null),
    lh_test_entry_of(memory_set_pattern_death, null_dst),
    lh_test_entry_of(memory_set_pattern_death, null_src),
    lh_test_entry_of(memory_find_death, null_lhs),
    lh_test_entry_of(memory_find_death, null_rhs),
    lh_test_entry_of(memory_scan_death, null_lhs),
    lh_test_entry_of(memory_scan_death, null_rhs),
    lh_test_entry_of(memory_rfind_death, null_lhs),
    lh_test_entry_of(memory_rfind_death, null_rhs),
    lh_test_entry_of(memory_xor, uses_the_smallest_of_three_sizes),
    lh_test_entry_of(memory_is_unbounded, only_the_scan_bound),
    lh_test_entry_of(memory_is_equal, answers_compare_as_yes_or_no),
    lh_test_entry_of(memory_find_byte_by_step, walks_the_grid),
    lh_test_entry_of(memory_find_unit_by_step, matches_whole_units_only),
    lh_test_entry_of(memory_find_unit, agrees_with_the_unit_walk),
    lh_test_entry_of(memory_find_needle_by_step, compares_only_where_the_first_byte_matches),
    lh_test_entry_of(memory_find_unit, skips_hits_off_the_unit_grid),
    lh_test_entry_of(memory_get_last_step_offset, rounds_down_to_the_grid),
    lh_test_entry_of(memory_rfind_needle_by_step, walks_back_on_the_grid),
    lh_test_entry_of(memory_scan, reads_nothing_past_the_sentinel),
};

const lh_test_list_t lh_core_memory_tests = lh_test_list_initializer(entries);
