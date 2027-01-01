#include <string.h>

#include <lh/core/crypto/ed25519/point.h>
#include <lh/core/crypto/sha.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

#include <string.h>

/* Encodings of [k]B from the reference code of RFC 8032 section 6 (Python). */
static const lh_byte_t b1[32] = {0x58, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66,
                                 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66,
                                 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66};
static const lh_byte_t b2[32] = {0xc9, 0xa3, 0xf8, 0x6a, 0xae, 0x46, 0x5f, 0x0e, 0x56, 0x51, 0x38,
                                 0x64, 0x51, 0x0f, 0x39, 0x97, 0x56, 0x1f, 0xa2, 0xc9, 0xe8, 0x5e,
                                 0xa2, 0x1d, 0xc2, 0x29, 0x23, 0x09, 0xf3, 0xcd, 0x60, 0x22};
static const lh_byte_t b3[32] = {0xd4, 0xb4, 0xf5, 0x78, 0x48, 0x68, 0xc3, 0x02, 0x04, 0x03, 0x24,
                                 0x67, 0x17, 0xec, 0x16, 0x9f, 0xf7, 0x9e, 0x26, 0x60, 0x8e, 0xa1,
                                 0x26, 0xa1, 0xab, 0x69, 0xee, 0x77, 0xd1, 0xb1, 0x67, 0x12};
static const lh_byte_t b7[32] = {0xb8, 0x62, 0x40, 0x9f, 0xb5, 0xc4, 0xc4, 0x12, 0x3d, 0xf2, 0xab,
                                 0xf7, 0x46, 0x2b, 0x88, 0xf0, 0x41, 0xad, 0x36, 0xdd, 0x68, 0x64,
                                 0xce, 0x87, 0x2f, 0xd5, 0x47, 0x2b, 0xe3, 0x63, 0xc5, 0xb1};
static const lh_byte_t b_2_252_minus_1[32] = {
    0xee, 0x16, 0xe4, 0x09, 0x9c, 0xbf, 0x9b, 0x5d, 0x45, 0x6e, 0xce, 0x25, 0x4d, 0xed, 0x2b, 0x24,
    0x1d, 0x1f, 0x5d, 0xe8, 0x47, 0x6d, 0x79, 0xd7, 0x33, 0xcd, 0xe6, 0x87, 0xef, 0x10, 0x25, 0xc9};
static const lh_byte_t b_minus_1[32] = {
    0x58, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66,
    0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0xe6};
static const lh_byte_t b_all_ones[32] = {
    0xdb, 0x27, 0xfe, 0x4b, 0x7a, 0x4b, 0xeb, 0x8c, 0x1b, 0x8c, 0x38, 0xa2, 0x1e, 0x94, 0x3a, 0x85,
    0x23, 0x04, 0xc9, 0xbb, 0x30, 0x35, 0xa5, 0xf3, 0x66, 0x26, 0xb5, 0x11, 0x62, 0xa6, 0x8f, 0x9c};
static const lh_byte_t neutral[32] = {1};

static const lh_byte_t l_bytes[32] = {
    0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10};

struct scalar
{
    lh_byte_t data[32];
};

typedef struct scalar scalar_t;

scalar_t
scalar_of(lh_u32_t k)
{
    scalar_t s = {{0}};

    s.data[0] = (lh_byte_t)k;
    s.data[1] = (lh_byte_t)(k >> 8);
    return s;
}

lh_void
check_scalarbase(lh_test_t *test, const lh_byte_t *scalar_t, const lh_byte_t *expected)
{
    lh_byte_t out[32] = {0};

    lh_crypto_ed25519_point_scalarbase(out, scalar_t);
    lh_test_check_bytes_eq(test, out, expected, sizeof(out));
}

lh_void
check_point(lh_test_t *test, const lh_crypto_ed25519_point_t *p, const lh_byte_t *expected)
{
    lh_byte_t out[32] = {0};

    lh_crypto_ed25519_point_to_bytes(out, p);
    lh_test_check_bytes_eq(test, out, expected, sizeof(out));
}

lh_void
crypto_ed25519_point_scalarbase_small_multiples(lh_test_t *test)
{
    check_scalarbase(test, scalar_of(1).data, b1);
    check_scalarbase(test, scalar_of(2).data, b2);
    check_scalarbase(test, scalar_of(3).data, b3);
    check_scalarbase(test, scalar_of(7).data, b7);
}

lh_void
crypto_ed25519_point_scalarbase_large_scalars(lh_test_t *test)
{
    lh_byte_t s[32];

    memset(s, 0xff, sizeof(s));
    s[31] = 0x0fu; /* 2^252 - 1 */
    check_scalarbase(test, s, b_2_252_minus_1);
    lh_byte_t l_minus_1[32];
    memcpy(l_minus_1, l_bytes, sizeof(l_minus_1));
    l_minus_1[0] -= 1u;
    check_scalarbase(test, l_minus_1, b_minus_1);
    check_scalarbase(test, l_bytes, neutral);
    check_scalarbase(test, scalar_of(0).data, neutral);
    memset(s, 0xff, sizeof(s)); /* 2^256 - 1: any 256-bit scalar is fine */
    check_scalarbase(test, s, b_all_ones);
}

lh_void
crypto_ed25519_point_zero_is_the_neutral_point(lh_test_t *test)
{
    lh_crypto_ed25519_point_t p;
    lh_crypto_ed25519_point_zero(&p);
    check_point(test, &p, neutral);
}

lh_void
crypto_ed25519_point_from_bytes_gives_the_negation(lh_test_t *test)
{
    lh_crypto_ed25519_point_t minus_b;
    lh_test_require(test, lh_crypto_ed25519_point_from_bytes_neg_vartime(&minus_b, b1));
    check_point(test, &minus_b, b_minus_1);
    lh_crypto_ed25519_point_t b;
    lh_test_require(test, lh_crypto_ed25519_point_from_bytes_neg_vartime(&b, b_minus_1));
    check_point(test, &b, b1);
}

lh_void
crypto_ed25519_point_from_bytes_refuses_a_y_off_the_curve(lh_test_t *test)
{
    /* y = 2 has no x on the curve (the reference code finds none). */
    lh_crypto_ed25519_point_t p;
    lh_test_check(test, !lh_crypto_ed25519_point_from_bytes_neg_vartime(&p, scalar_of(2).data));
}

lh_void
crypto_ed25519_point_double_add_and_sub_agree_with_multiples(lh_test_t *test)
{
    lh_crypto_ed25519_point_t b;
    lh_crypto_ed25519_point_scalarmult_base(&b, scalar_of(1).data);
    lh_crypto_ed25519_point_t tmp;
    lh_crypto_ed25519_point_t two_b;
    lh_crypto_ed25519_point_double(&two_b, &b, &tmp);
    check_point(test, &two_b, b2);

    lh_crypto_ed25519_point_cached_t cached_b;
    lh_crypto_ed25519_point_cache(&cached_b, &b);
    lh_crypto_ed25519_point_t sum;
    lh_crypto_ed25519_point_add(&sum, &b, &cached_b);
    check_point(test, &sum, b2);
    lh_crypto_ed25519_point_add(&sum, &sum, &cached_b);
    check_point(test, &sum, b3);
    lh_crypto_ed25519_point_sub(&sum, &sum, &cached_b);
    check_point(test, &sum, b2);
}

/* RFC 8032 section 7.1, test 1: the empty message. */
static const lh_byte_t rfc_public[32] = {
    0xd7, 0x5a, 0x98, 0x01, 0x82, 0xb1, 0x0a, 0xb7, 0xd5, 0x4b, 0xfe, 0xd3, 0xc9, 0x64, 0x07, 0x3a,
    0x0e, 0xe1, 0x72, 0xf3, 0xda, 0xa6, 0x23, 0x25, 0xaf, 0x02, 0x1a, 0x68, 0xf7, 0x07, 0x51, 0x1a};
static const lh_byte_t rfc_signature[64] = {
    0xe5, 0x56, 0x43, 0x00, 0xc3, 0x60, 0xac, 0x72, 0x90, 0x86, 0xe2, 0xcc, 0x80, 0x6e, 0x82, 0x8a,
    0x84, 0x87, 0x7f, 0x1e, 0xb8, 0xe5, 0xd9, 0x74, 0xd8, 0x73, 0xe0, 0x65, 0x22, 0x49, 0x01, 0x55,
    0x5f, 0xb8, 0x82, 0x15, 0x90, 0xa3, 0x3b, 0xac, 0xc6, 0x1e, 0x39, 0x70, 0x1c, 0xf9, 0xb4, 0x6b,
    0xd2, 0x5b, 0xf5, 0xf0, 0x59, 0x5b, 0xbe, 0x24, 0x65, 0x51, 0x41, 0x43, 0x8e, 0x7a, 0x10, 0x0b};

/* h = SHA-512(R || A || M) mod L, M empty. */
lh_void
rfc_h(lh_test_t *test, lh_byte_t *h, const lh_byte_t *signature, const lh_byte_t *public_key)
{
    lh_byte_t input[64];
    lh_byte_t hash[64] = {0};

    memcpy(input, signature, 32U);
    memcpy(input + 32, public_key, 32U);
    lh_test_check_gt(
        test, lh_crypto_sha_hash(lh_crypto_sha_kind_512, input, sizeof(input), hash, sizeof(hash)),
        0u);
    lh_crypto_ed25519_scalar_reduce(h, hash);
}

lh_void
crypto_ed25519_point_check_equation_holds_for_the_rfc_8032_signature(lh_test_t *test)
{
    lh_byte_t h[32];

    rfc_h(test, h, rfc_signature, rfc_public);
    lh_test_check(test, lh_crypto_ed25519_point_check_equation(rfc_signature, rfc_public, h));
}

lh_void
crypto_ed25519_point_check_equation_fails_for_a_changed_s_r_or_h(lh_test_t *test)
{
    lh_byte_t h[32];

    rfc_h(test, h, rfc_signature, rfc_public);
    lh_byte_t bad_s[64];
    memcpy(bad_s, rfc_signature, sizeof(bad_s));
    bad_s[40] ^= 1u;
    lh_test_check(test, !lh_crypto_ed25519_point_check_equation(bad_s, rfc_public, h));
    lh_byte_t bad_r[64];
    memcpy(bad_r, rfc_signature, sizeof(bad_r));
    bad_r[3] ^= 1u;
    lh_test_check(test, !lh_crypto_ed25519_point_check_equation(bad_r, rfc_public, h));
    lh_byte_t bad_h[32];
    memcpy(bad_h, h, sizeof(bad_h));
    bad_h[0] ^= 1u;
    lh_test_check(test, !lh_crypto_ed25519_point_check_equation(rfc_signature, rfc_public, bad_h));
}

lh_void
crypto_ed25519_point_check_equation_refuses_an_s_at_or_above_l(lh_test_t *test)
{
    lh_byte_t h[32];

    rfc_h(test, h, rfc_signature, rfc_public);
    lh_byte_t malleable[64];
    memcpy(malleable, rfc_signature, sizeof(malleable));
    /* S + L is the same scalar, but must be refused. */
    lh_u64_t carry = 0;
    for (int i = 0; i < 32; ++i)
    {
        carry += (lh_u64_t)(malleable[32 + i]) + l_bytes[i];
        malleable[32 + i] = (lh_byte_t)carry;
        carry >>= 8;
    }
    lh_test_check(test, !lh_crypto_ed25519_point_check_equation(malleable, rfc_public, h));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(crypto_ed25519_point, scalarbase_small_multiples),
    lh_test_entry_of(crypto_ed25519_point, scalarbase_large_scalars),
    lh_test_entry_of(crypto_ed25519_point, zero_is_the_neutral_point),
    lh_test_entry_of(crypto_ed25519_point, from_bytes_gives_the_negation),
    lh_test_entry_of(crypto_ed25519_point, from_bytes_refuses_a_y_off_the_curve),
    lh_test_entry_of(crypto_ed25519_point, double_add_and_sub_agree_with_multiples),
    lh_test_entry_of(crypto_ed25519_point, check_equation_holds_for_the_rfc_8032_signature),
    lh_test_entry_of(crypto_ed25519_point, check_equation_fails_for_a_changed_s_r_or_h),
    lh_test_entry_of(crypto_ed25519_point, check_equation_refuses_an_s_at_or_above_l),
};

const lh_test_list_t lh_core_crypto_ed25519_point_tests = lh_test_list_initializer(entries);
