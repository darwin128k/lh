/**
 * @file tokens.c
 * @brief DEFLATE block token buffer bricks.
 */

#include <stdlib.h>

#include <lh/core/compress/deflate/tokens.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_compress_deflate_tokens_t *
make_tokens(lh_void)
{
    lh_compress_deflate_tokens_t *tokens = malloc(sizeof(*tokens));
    lh_compress_deflate_tokens_reset(tokens);
    return tokens;
    free(tokens);
}

lh_void
compress_deflate_tokens_reset_empties_and_count_round_trips(lh_test_t *test)
{
    lh_compress_deflate_tokens_t *tokens = malloc(sizeof(*tokens));
    lh_compress_deflate_tokens_set_count(tokens, 7U);
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_count(tokens), 7U);
    lh_compress_deflate_tokens_reset(tokens);
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_count(tokens), 0U);
    lh_test_check(test, !lh_compress_deflate_tokens_is_full(tokens));
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_values(tokens),
                     lh_compress_deflate_tokens_get_values_mut(tokens));
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_distances(tokens),
                     lh_compress_deflate_tokens_get_distances_mut(tokens));
    free(tokens);
}

lh_void
compress_deflate_tokens_stores_literals_and_matches_in_order(lh_test_t *test)
{
    lh_compress_deflate_tokens_t *tokens = make_tokens();
    lh_compress_deflate_tokens_push_literal(tokens, 0xffU);
    lh_compress_deflate_tokens_push_match(tokens, 3U, 1U);
    lh_compress_deflate_tokens_push_match(tokens, 258U, 32768U);
    lh_test_require_eq(test, lh_compress_deflate_tokens_get_count(tokens), 3U);
    lh_test_check(test, lh_compress_deflate_tokens_is_literal(tokens, 0U));
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_literal(tokens, 0U), 0xffU);
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_distance(tokens, 0U), 0U);
    lh_test_check(test, !lh_compress_deflate_tokens_is_literal(tokens, 1U));
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_length(tokens, 1U), 3U);
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_distance(tokens, 1U), 1U);
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_length(tokens, 2U), 258U);
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_distance(tokens, 2U), 32768U);
    free(tokens);
}

lh_void
compress_deflate_tokens_rejects_out_of_range_matches(lh_test_t *test)
{
    lh_compress_deflate_tokens_t *tokens = make_tokens();
    lh_test_check(test, !lh_compress_deflate_tokens_try_push_match(tokens, 2U, 1U));
    lh_test_check(test, !lh_compress_deflate_tokens_try_push_match(tokens, 259U, 1U));
    lh_test_check(test, !lh_compress_deflate_tokens_try_push_match(tokens, 3U, 0U));
    lh_test_check(test, !lh_compress_deflate_tokens_try_push_match(tokens, 3U, 32769U));
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_count(tokens), 0U);
    lh_test_check_death(test, lh_compress_deflate_tokens_push_match(tokens, 2U, 1U));
    free(tokens);
}

lh_void
compress_deflate_tokens_refuses_a_token_past_the_limit(lh_test_t *test)
{
    lh_compress_deflate_tokens_t *tokens = make_tokens();
    for (lh_usize_t i = 0U; i < LH_COMPRESS_DEFLATE_TOKENS_LIMIT; ++i)
    {
        lh_compress_deflate_tokens_push_literal(tokens, 'x');
    }
    lh_test_check(test, lh_compress_deflate_tokens_is_full(tokens));
    lh_test_check(test, !lh_compress_deflate_tokens_try_push_literal(tokens, 'y'));
    lh_test_check(test, !lh_compress_deflate_tokens_try_push_match(tokens, 3U, 1U));
    lh_test_check_eq(test, lh_compress_deflate_tokens_get_count(tokens),
                     LH_COMPRESS_DEFLATE_TOKENS_LIMIT);
    lh_test_check_death(test, lh_compress_deflate_tokens_push_literal(tokens, 'y'));
    free(tokens);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(compress_deflate_tokens, reset_empties_and_count_round_trips),
    lh_test_entry_of(compress_deflate_tokens, stores_literals_and_matches_in_order),
    lh_test_entry_of(compress_deflate_tokens, rejects_out_of_range_matches),
    lh_test_entry_of(compress_deflate_tokens, refuses_a_token_past_the_limit),
};

const lh_test_list_t lh_core_compress_deflate_tokens_tests = lh_test_list_initializer(entries);
