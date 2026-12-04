/**
 * @file bucket.h
 * @brief A token bucket for a byte rate: what is spent comes back at the rate,
 *        up to a burst.
 *
 * The bucket is one number, its level, which the caller keeps: the tokens it
 * holds, in parts of a token (::LH_LIBRARY_OPTION_HTTP_LIMIT_BUCKET_SCALE, a
 * thousand by default). The rate and the burst are whole tokens (bytes) a second. Counting
 * in parts makes the refill exact in integers: the scale is a whole number of
 * thousandths, so @p per_second tokens a second are a whole number of parts a
 * millisecond, and a bucket refilled every millisecond at 500 bytes a second
 * gains half a byte each time instead of losing it to rounding.
 *
 * The level may go below zero when more is sent than it holds (an
 * overdraft); it then refills from there.
 */

#ifndef LH_HTTP_LIMIT_BUCKET_H
#define LH_HTTP_LIMIT_BUCKET_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The level that holds @p tokens whole tokens. */
lh_s64_t
lh_http_limit_bucket_from_tokens(lh_s64_t tokens);

/**
 * @brief The whole tokens a bucket at @p level can spend now: `0` when the
 *        level is not above zero.
 */
lh_s64_t
lh_http_limit_bucket_get_available(lh_s64_t level);

/** @brief The level after @p tokens whole tokens are spent from @p level. */
lh_s64_t
lh_http_limit_bucket_get_spent(lh_s64_t level, lh_s64_t tokens);

/**
 * @brief The level a bucket has @p elapsed_ms after it was at @p level.
 *
 * @param level      The level then, in parts of a token; may be negative after an
 *                   overdraft.
 * @param elapsed_ms Milliseconds since then; zero or a negative time adds
 *                   nothing.
 * @param per_second Whole tokens that come back each second; zero or
 *                   negative adds nothing.
 * @param burst      The most the bucket holds, in whole tokens, not negative.
 * @return The new level, at most `burst` tokens. No overflow for any
 *         @p elapsed_ms: a time long enough to fill the bucket gives the burst.
 */
lh_s64_t
lh_http_limit_bucket_get_refilled(lh_s64_t level, lh_s64_t elapsed_ms, lh_s64_t per_second,
                                  lh_s64_t burst);

LH_COMPILER_EXTERN_C_END

#endif /* LH_HTTP_LIMIT_BUCKET_H */
