/**
 * @file bucket.c
 * @brief Refilling a token bucket, in parts of a token.
 */

#include <lh/core/http/limit/bucket.h>

#include <lh/core/library/fallback.h>
#include <lh/core/math/ops.h>
#include <lh/core/util/return.h>

/* The parts of a token a level counts in (CMake option, a multiple of 1000). */
#define LH_HTTP_LIMIT_BUCKET_SCALE (LH_LIBRARY_OPTION_HTTP_LIMIT_BUCKET_SCALE + 0)

/* The parts one token a second brings back each millisecond. */
#define LH_HTTP_LIMIT_BUCKET_SCALE_PER_MS (LH_HTTP_LIMIT_BUCKET_SCALE / 1000)

lh_s64_t
lh_http_limit_bucket_from_tokens(lh_s64_t tokens)
{
    return lh_math_mul(tokens, LH_HTTP_LIMIT_BUCKET_SCALE);
}

lh_s64_t
lh_http_limit_bucket_get_available(lh_s64_t level)
{
    lh_return_ifn(lh_math_gt(level, 0), 0);
    return lh_math_div(level, LH_HTTP_LIMIT_BUCKET_SCALE);
}

lh_s64_t
lh_http_limit_bucket_get_spent(lh_s64_t level, lh_s64_t tokens)
{
    return lh_math_sub(level, lh_http_limit_bucket_from_tokens(tokens));
}

lh_s64_t
lh_http_limit_bucket_get_refilled(lh_s64_t level, lh_s64_t elapsed_ms, lh_s64_t per_second,
                                  lh_s64_t burst)
{
    const lh_s64_t full = lh_http_limit_bucket_from_tokens(burst);
    lh_return_if(lh_math_ge(level, full), full);
    lh_return_ifn(lh_math_gt(elapsed_ms, 0) && lh_math_gt(per_second, 0), level);
    /* per_second tokens a second are per_second * SCALE_PER_MS parts a
       millisecond. A time that fills the gap gives the burst, so the product
       below stays under the gap and cannot overflow; the time is found by
       dividing the gap by each factor in turn, never multiplying them.
       token_ms: the gap in what one token a second brings each millisecond. */
    const lh_s64_t gap = lh_math_sub(full, level);
    const lh_s64_t token_ms = lh_math_div_ceil(gap, LH_HTTP_LIMIT_BUCKET_SCALE_PER_MS);
    lh_return_if(lh_math_ge(elapsed_ms, lh_math_div_ceil(token_ms, per_second)), full);
    return lh_math_add(level, lh_math_mul(lh_math_mul(elapsed_ms, per_second),
                                          LH_HTTP_LIMIT_BUCKET_SCALE_PER_MS));
}
