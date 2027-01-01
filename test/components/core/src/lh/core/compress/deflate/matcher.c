/**
 * @file matcher.c
 * @brief Hash-chain match finder bricks.
 */

#include <stdlib.h>
#include <string.h>

#include <lh/core/compress/deflate/matcher.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

#include <stdlib.h>
#include <string.h>

const lh_byte_t *
bytes(const char *text)
{
    return (const lh_byte_t *)text;
}

lh_compress_deflate_matcher_t *
make_matcher(lh_usize_t chain_limit)
{
    lh_compress_deflate_matcher_t *matcher =
        (lh_compress_deflate_matcher_t *)malloc(sizeof(*matcher));

    lh_compress_deflate_matcher_init(matcher, chain_limit);
    return matcher;
}

lh_void
compress_deflate_matcher_init_sets_chain_limit_and_clears_heads(lh_test_t *test)
{
    lh_compress_deflate_matcher_t *matcher =
        (lh_compress_deflate_matcher_t *)malloc(sizeof(*matcher));
    lh_compress_deflate_matcher_get_head_mut(matcher)[7] = 99U;
    lh_compress_deflate_matcher_init(matcher, 5U);
    lh_test_check_eq(test, lh_compress_deflate_matcher_get_chain_limit(matcher), 5U);
    lh_test_check_eq(test, lh_compress_deflate_matcher_get_head(matcher)[7], 0U);
    lh_compress_deflate_matcher_set_chain_limit(matcher, 9U);
    lh_compress_deflate_matcher_get_head_mut(matcher)[7] = 99U;
    lh_compress_deflate_matcher_reset(matcher);
    lh_test_check_eq(test, lh_compress_deflate_matcher_get_chain_limit(matcher), 9U);
    lh_test_check_eq(test, lh_compress_deflate_matcher_get_head(matcher)[7], 0U);
    free(matcher);
}

lh_void
compress_deflate_matcher_get_hash_depends_on_three_bytes_and_stays_in_range(lh_test_t *test)
{
    static const char text[] = "abcabd\xff\xff\xff";
    static const char other[] = "abcZ";
    lh_test_check_eq(test, lh_compress_deflate_matcher_get_hash(bytes(text)),
                     lh_compress_deflate_matcher_get_hash(bytes(other)));
    lh_test_check_ne(test, lh_compress_deflate_matcher_get_hash(bytes(text)),
                     lh_compress_deflate_matcher_get_hash(bytes(text) + 3U));
    lh_test_check_lt(test, lh_compress_deflate_matcher_get_hash(bytes(text) + 6U),
                     LH_COMPRESS_DEFLATE_MATCHER_HASH_SIZE);
}

lh_void
compress_deflate_matcher_get_match_size_stops_at_difference_end_and_maximum(lh_test_t *test)
{
    static const char text[] = "abcdabcx";
    lh_test_check_eq(
        test, lh_compress_deflate_matcher_get_match_size(bytes(text), (sizeof(text) - 1U), 0U, 4U),
        3U);
    char run[300];
    memset(run, 'z', sizeof(run));
    lh_test_check_eq(
        test, lh_compress_deflate_matcher_get_match_size(bytes(run), sizeof(run), 0U, 1U), 258U);
    lh_test_check_eq(
        test, lh_compress_deflate_matcher_get_match_size(bytes(run), sizeof(run), 0U, 295U), 5U);
}

lh_void
compress_deflate_matcher_can_improve_compares_the_byte_after_the_length(lh_test_t *test)
{
    static const char text[] = "abcdabcx";
    lh_test_check(test, lh_compress_deflate_matcher_can_improve(bytes(text), 0U, 4U, 0U));
    lh_test_check(test, lh_compress_deflate_matcher_can_improve(bytes(text), 0U, 4U, 2U));
    lh_test_check(test, !lh_compress_deflate_matcher_can_improve(bytes(text), 0U, 4U, 3U));
    lh_test_check(test, !lh_compress_deflate_matcher_can_improve(bytes(text), 1U, 4U, 0U));
}

lh_void
compress_deflate_matcher_stops_at_a_match_reaching_the_input_end(lh_test_t *test)
{
    static const char text[] = "abcdabcdabcd";
    lh_compress_deflate_matcher_t *matcher = make_matcher(8U);
    for (lh_usize_t i = 0U; i < 8U; ++i)
    {
        lh_compress_deflate_matcher_insert(matcher, bytes(text), sizeof(text) - 1U, i);
    }
    lh_usize_t length = 0U;
    lh_usize_t distance = 0U;
    lh_compress_deflate_matcher_find(matcher, bytes(text), (sizeof(text) - 1U), 8U, &length,
                                     &distance);
    lh_test_check_eq(test, length, 4U);
    lh_test_check_eq(test, distance, 4U);
    free(matcher);
}

lh_void
compress_deflate_matcher_finds_longest_inserted_match_within_window(lh_test_t *test)
{
    static const char text[] = "abcXabcdYabcdZ";
    lh_compress_deflate_matcher_t *matcher = make_matcher(8U);
    for (lh_usize_t i = 0U; i < 9U; ++i)
    {
        lh_compress_deflate_matcher_insert(matcher, bytes(text), sizeof(text) - 1U, i);
    }
    lh_usize_t length = 0U;
    lh_usize_t distance = 0U;
    lh_compress_deflate_matcher_find(matcher, bytes(text), (sizeof(text) - 1U), 9U, &length,
                                     &distance);
    lh_test_check_eq(test, length, 4U);
    lh_test_check_eq(test, distance, 5U);
    free(matcher);
}

lh_void
compress_deflate_matcher_chain_limit_bounds_the_search(lh_test_t *test)
{
    static const char text[] = "abcdeXabcYabcde";
    lh_compress_deflate_matcher_t *matcher = make_matcher(1U);
    for (lh_usize_t i = 0U; i < 10U; ++i)
    {
        lh_compress_deflate_matcher_insert(matcher, bytes(text), sizeof(text) - 1U, i);
    }
    lh_usize_t length = 0U;
    lh_usize_t distance = 0U;
    lh_test_require(test, lh_compress_deflate_matcher_try_find(
                              matcher, bytes(text), (sizeof(text) - 1U), 10U, &length, &distance));
    lh_test_check_eq(test, length, 3U);
    lh_test_check_eq(test, distance, 4U);
    lh_compress_deflate_matcher_set_chain_limit(matcher, 8U);
    lh_test_require(test, lh_compress_deflate_matcher_try_find(
                              matcher, bytes(text), (sizeof(text) - 1U), 10U, &length, &distance));
    lh_test_check_eq(test, length, 5U);
    lh_test_check_eq(test, distance, 10U);
    free(matcher);
}

lh_void
compress_deflate_matcher_ignores_positions_beyond_window_and_reports_misses(lh_test_t *test)
{
    static char text[LH_COMPRESS_DEFLATE_WINDOW_SIZE + 8U];
    for (lh_usize_t i = 0U; i < sizeof(text); ++i)
    {
        text[i] = (char)('a' + (i * 7U + i / 26U) % 26U);
    }
    memcpy(text, "QRST", 4U);
    memcpy(text + LH_COMPRESS_DEFLATE_WINDOW_SIZE + 1U, "QRST", 4U);
    lh_compress_deflate_matcher_t *matcher = make_matcher(4096U);
    lh_compress_deflate_matcher_insert(matcher, bytes(text), sizeof(text), 0U);
    lh_usize_t length = 7U;
    lh_usize_t distance = 7U;
    lh_test_check(test, !lh_compress_deflate_matcher_try_find(matcher, bytes(text), sizeof(text),
                                                              LH_COMPRESS_DEFLATE_WINDOW_SIZE + 1U,
                                                              &length, &distance));
    lh_test_check_eq(test, length, 7U);
    lh_test_check_eq(test, distance, 7U);
    lh_test_check(test, !lh_compress_deflate_matcher_try_find(matcher, bytes(text), 2U, 0U, &length,
                                                              &distance));
    lh_test_check_death(
        test, lh_compress_deflate_matcher_find(matcher, bytes(text), 2U, 0U, &length, &distance));
    free(matcher);
}

lh_void
compress_deflate_matcher_zero_chain_limit_disables_matching(lh_test_t *test)
{
    static const char text[] = "abcabc";
    lh_compress_deflate_matcher_t *matcher = make_matcher(0U);
    for (lh_usize_t i = 0U; i < 3U; ++i)
    {
        lh_compress_deflate_matcher_insert(matcher, bytes(text), sizeof(text) - 1U, i);
    }
    lh_usize_t length = 0U;
    lh_usize_t distance = 0U;
    lh_test_check(test, !lh_compress_deflate_matcher_try_find(
                            matcher, bytes(text), (sizeof(text) - 1U), 3U, &length, &distance));
    free(matcher);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(compress_deflate_matcher, init_sets_chain_limit_and_clears_heads),
    lh_test_entry_of(compress_deflate_matcher_get_hash, depends_on_three_bytes_and_stays_in_range),
    lh_test_entry_of(compress_deflate_matcher_get_match_size, stops_at_difference_end_and_maximum),
    lh_test_entry_of(compress_deflate_matcher_can_improve, compares_the_byte_after_the_length),
    lh_test_entry_of(compress_deflate_matcher, stops_at_a_match_reaching_the_input_end),
    lh_test_entry_of(compress_deflate_matcher, finds_longest_inserted_match_within_window),
    lh_test_entry_of(compress_deflate_matcher, chain_limit_bounds_the_search),
    lh_test_entry_of(compress_deflate_matcher, ignores_positions_beyond_window_and_reports_misses),
    lh_test_entry_of(compress_deflate_matcher, zero_chain_limit_disables_matching),
};

const lh_test_list_t lh_core_compress_deflate_matcher_tests = lh_test_list_initializer(entries);
