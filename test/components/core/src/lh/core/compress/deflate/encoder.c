/**
 * @file encoder.c
 * @brief DEFLATE encoder state bricks.
 */

#include <stdlib.h>

#include <lh/core/compress/deflate/encoder.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
compress_deflate_encoder_init_prepares_the_matcher_and_empties_the_tokens(lh_test_t *test)
{
    lh_compress_deflate_encoder_t *encoder = malloc(sizeof(*encoder));
    lh_compress_deflate_tokens_set_count(lh_compress_deflate_encoder_get_tokens_mut(encoder), 5U);
    lh_compress_deflate_matcher_get_head_mut(
        lh_compress_deflate_encoder_get_matcher_mut(encoder))[3] = 9U;
    lh_compress_deflate_encoder_init(encoder, 12U);
    const lh_compress_deflate_encoder_t *view = encoder;
    lh_test_check_eq(
        test,
        lh_compress_deflate_matcher_get_chain_limit(lh_compress_deflate_encoder_get_matcher(view)),
        12U);
    lh_test_check_eq(
        test,
        lh_compress_deflate_matcher_get_head(lh_compress_deflate_encoder_get_matcher(view))[3], 0U);
    lh_test_check_eq(
        test, lh_compress_deflate_tokens_get_count(lh_compress_deflate_encoder_get_tokens(view)),
        0U);
    lh_test_check_eq(test, lh_compress_deflate_encoder_get_matcher(view),
                     lh_compress_deflate_encoder_get_matcher_mut(encoder));
    lh_test_check_eq(test, lh_compress_deflate_encoder_get_tokens(view),
                     lh_compress_deflate_encoder_get_tokens_mut(encoder));
    free(encoder);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(compress_deflate_encoder, init_prepares_the_matcher_and_empties_the_tokens),
};

const lh_test_list_t lh_core_compress_deflate_encoder_tests = lh_test_list_initializer(entries);
