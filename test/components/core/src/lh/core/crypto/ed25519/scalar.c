#include <string.h>

#include <lh/core/crypto/ed25519/scalar.h>
#include <lh/test/check.h>
#include <lh/test/items.h>
#include <lh/test/list.h>

/* The expected values below were computed with Python's integers. */

static const lh_byte_t l_bytes[LH_CRYPTO_ED25519_SCALAR_SIZE] = {
    0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10};

lh_void
l_plus(lh_u32_t *w, lh_u32_t n)
{
    const lh_u32_t *l = lh_crypto_ed25519_scalar_get_l();
    lh_u64_t carry = n;
    for (size_t i = 0; i < LH_CRYPTO_ED25519_SCALAR_WORDS; ++i)
    {
        carry += l[i];
        w[i] = (lh_u32_t)carry;
        carry >>= 32;
    }
}

lh_void
crypto_ed25519_scalar_l_is_the_group_order(lh_test_t *test)
{
    const lh_u32_t *l = lh_crypto_ed25519_scalar_get_l();
    for (size_t i = 0; i < LH_CRYPTO_ED25519_SCALAR_WORDS; ++i)
    {
        const lh_u32_t expected = (lh_u32_t)(l_bytes[4 * i]) | (lh_u32_t)(l_bytes[4 * i + 1]) << 8 |
                                  (lh_u32_t)(l_bytes[4 * i + 2]) << 16 |
                                  (lh_u32_t)(l_bytes[4 * i + 3]) << 24;
        lh_test_at(test, i);
        lh_test_check_eq(test, l[i], expected);
    }
}

lh_void
crypto_ed25519_scalar_trim_clears_and_sets_the_rfc_8032_bits(lh_test_t *test)
{
    lh_byte_t s[LH_CRYPTO_ED25519_SCALAR_SIZE];
    memset(s, 0xffu, sizeof(s));
    lh_crypto_ed25519_scalar_trim(s, s);
    lh_test_check_eq(test, s[0], 0xf8u);
    lh_test_check_eq(test, s[31], 0x7fu);
    memset(s, 0x00u, sizeof(s));
    lh_crypto_ed25519_scalar_trim(s, s);
    lh_test_check_eq(test, s[0], 0x00u);
    lh_test_check_eq(test, s[31], 0x40u);
}

lh_void
crypto_ed25519_scalar_get_bit_reads_little_endian_bits_and_minus_one_is_zero(lh_test_t *test)
{
    lh_byte_t s[LH_CRYPTO_ED25519_SCALAR_SIZE] = {0};
    s[0] = 0x01u;
    s[1] = 0x80u;
    s[31] = 0x80u;
    lh_test_check_eq(test, lh_crypto_ed25519_scalar_get_bit(s, -1), 0);
    lh_test_check_eq(test, lh_crypto_ed25519_scalar_get_bit(s, 0), 1);
    lh_test_check_eq(test, lh_crypto_ed25519_scalar_get_bit(s, 1), 0);
    lh_test_check_eq(test, lh_crypto_ed25519_scalar_get_bit(s, 15), 1);
    lh_test_check_eq(test, lh_crypto_ed25519_scalar_get_bit(s, 255), 1);
}

lh_void
crypto_ed25519_scalar_is_above_l_is_at_or_above(lh_test_t *test)
{
    lh_u32_t below[LH_CRYPTO_ED25519_SCALAR_WORDS];
    lh_u32_t at_l[LH_CRYPTO_ED25519_SCALAR_WORDS];
    lh_u32_t above[LH_CRYPTO_ED25519_SCALAR_WORDS];

    l_plus(below, 0);
    l_plus(at_l, 0);
    l_plus(above, 1);
    below[0] -= 1u; /* L - 1: L's lowest word is not 0 */
    lh_test_check(test, !lh_crypto_ed25519_scalar_is_above_l(below));
    lh_test_check(test, lh_crypto_ed25519_scalar_is_above_l(at_l));
    lh_test_check(test, lh_crypto_ed25519_scalar_is_above_l(above));
    const lh_u32_t zero[LH_CRYPTO_ED25519_SCALAR_WORDS] = {0};
    lh_test_check(test, !lh_crypto_ed25519_scalar_is_above_l(zero));
}

lh_void
crypto_ed25519_scalar_remove_l_subtracts_only_at_or_above_l(lh_test_t *test)
{
    lh_u32_t r[LH_CRYPTO_ED25519_SCALAR_WORDS] = {0};
    lh_u32_t above[LH_CRYPTO_ED25519_SCALAR_WORDS];

    l_plus(above, 5);
    lh_crypto_ed25519_scalar_remove_l(r, above);
    lh_test_check_items_eq(test, r, LH_CRYPTO_ED25519_SCALAR_WORDS, lh_u32_t, 5u, 0, 0, 0, 0, 0, 0,
                           0);
    const lh_u32_t small[LH_CRYPTO_ED25519_SCALAR_WORDS] = {9u, 0, 0, 0, 0, 0, 0, 0};
    lh_crypto_ed25519_scalar_remove_l(r, small);
    lh_test_check_bytes_eq(test, r, small, sizeof(r));
}

lh_void
crypto_ed25519_scalar_multiply_adds_the_product_to_the_lower_half(lh_test_t *test)
{
    lh_u32_t p[16] = {0};
    p[0] = 7u;
    p[12] = 0xdeadbeefu; /* the upper half is ignored */
    const lh_u32_t a[LH_CRYPTO_ED25519_SCALAR_WORDS] = {0xffffffffu, 0, 0, 0, 0, 0, 0, 0};
    const lh_u32_t b[LH_CRYPTO_ED25519_SCALAR_WORDS] = {0xffffffffu, 0, 0, 0, 0, 0, 0, 0};
    lh_crypto_ed25519_scalar_multiply(p, a, b);
    /* (2^32 - 1)^2 + 7 = 0xfffffffe_00000008 */
    lh_test_check_eq(test, p[0], 0x00000008u);
    lh_test_check_eq(test, p[1], 0xfffffffeu);
    for (size_t i = 2; i < 16U; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, p[i], 0u);
    }
}

lh_void
crypto_ed25519_scalar_reduce_known_answers(lh_test_t *test)
{
    lh_byte_t r[LH_CRYPTO_ED25519_SCALAR_SIZE] = {0};
    lh_byte_t ones[2U * LH_CRYPTO_ED25519_SCALAR_SIZE];
    memset(ones, 0xffu, sizeof(ones));
    lh_crypto_ed25519_scalar_reduce(r, ones);
    lh_test_check_items_eq(test, r, LH_CRYPTO_ED25519_SCALAR_SIZE, lh_byte_t, 0x00, 0x0f, 0x9c,
                           0x44, 0xe3, 0x11, 0x06, 0xa4, 0x47, 0x93, 0x85, 0x68, 0xa7, 0x1b, 0x0e,
                           0xd0, 0x65, 0xbe, 0xf5, 0x17, 0xd2, 0x73, 0xec, 0xce, 0x3d, 0x9a, 0x30,
                           0x7c, 0x1b, 0x41, 0x99, 0x03);

    const lh_byte_t three_l_plus_7[2U * LH_CRYPTO_ED25519_SCALAR_SIZE] = {
        0xce, 0x7b, 0xe1, 0x16, 0x4f, 0x29, 0x37, 0x08, 0x83, 0xd6, 0xe6,
        0xe8, 0x9b, 0xed, 0x9c, 0x3e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30};
    lh_crypto_ed25519_scalar_reduce(r, three_l_plus_7);
    lh_test_check_items_eq(test, r, LH_CRYPTO_ED25519_SCALAR_SIZE, lh_byte_t, 7, 0, 0, 0, 0, 0, 0,
                           0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                           0);

    const lh_byte_t seed1[2U * LH_CRYPTO_ED25519_SCALAR_SIZE] = {
        0x72, 0x35, 0x54, 0x86, 0x58, 0xc8, 0x6f, 0x6c, 0xc4, 0x12, 0x4f, 0x31, 0x94,
        0xe4, 0xb6, 0xaf, 0xc9, 0x0c, 0xd0, 0x76, 0x93, 0x8c, 0x24, 0x57, 0x2f, 0x11,
        0xa5, 0x72, 0xe7, 0x26, 0x19, 0x1c, 0xa3, 0xed, 0x7e, 0x9f, 0x94, 0x42, 0xf5,
        0xe7, 0x0a, 0x1a, 0x78, 0x7d, 0x72, 0x16, 0x00, 0x08, 0x23, 0x83, 0x98, 0xdd,
        0xb1, 0x96, 0xfb, 0x02, 0xb2, 0xff, 0x98, 0x26, 0x60, 0x73, 0xe3, 0x16};
    lh_crypto_ed25519_scalar_reduce(r, seed1);
    lh_test_check_items_eq(test, r, LH_CRYPTO_ED25519_SCALAR_SIZE, lh_byte_t, 0xa7, 0xec, 0xf8,
                           0xb8, 0x1a, 0xfe, 0x3a, 0x90, 0x0e, 0xbe, 0x57, 0x25, 0x3f, 0x38, 0x81,
                           0xbe, 0x6d, 0xd8, 0x22, 0xfe, 0x06, 0x15, 0x54, 0x5c, 0x00, 0x3b, 0x8c,
                           0x74, 0x53, 0xec, 0x0c, 0x0e);

    const lh_byte_t seed2[2U * LH_CRYPTO_ED25519_SCALAR_SIZE] = {
        0x22, 0x0f, 0x0f, 0x83, 0xd9, 0xcd, 0x5d, 0x15, 0x3c, 0x6c, 0x8b, 0x4b, 0x82,
        0xc4, 0x97, 0x28, 0x9e, 0x66, 0x97, 0xe0, 0xf9, 0x55, 0x81, 0xea, 0x58, 0x8e,
        0xae, 0xb6, 0xe5, 0x08, 0xd0, 0xb7, 0x11, 0x7d, 0xa7, 0x03, 0x09, 0x1b, 0x7f,
        0xb0, 0xdd, 0x44, 0x1f, 0x6f, 0x5b, 0x5a, 0x16, 0x3c, 0x3d, 0x4d, 0xcb, 0x51,
        0xb6, 0x70, 0x98, 0x25, 0x0f, 0x94, 0x61, 0x8f, 0x29, 0xd1, 0xbe, 0x61};
    lh_crypto_ed25519_scalar_reduce(r, seed2);
    lh_test_check_items_eq(test, r, LH_CRYPTO_ED25519_SCALAR_SIZE, lh_byte_t, 0x1d, 0x66, 0xf5,
                           0x25, 0x3c, 0x77, 0x01, 0xa0, 0x07, 0x6b, 0xa3, 0x42, 0xb4, 0xe8, 0x0c,
                           0x08, 0x11, 0xab, 0x57, 0xbc, 0x17, 0x71, 0xfe, 0x79, 0xe6, 0x89, 0xde,
                           0x5c, 0x3d, 0x49, 0xdb, 0x05);
}

lh_void
crypto_ed25519_scalar_reduce_of_l_is_zero(lh_test_t *test)
{
    lh_byte_t w[2U * LH_CRYPTO_ED25519_SCALAR_SIZE] = {0};
    for (size_t i = 0; i < sizeof(l_bytes); ++i)
    {
        w[i] = l_bytes[i];
    }
    lh_byte_t r[LH_CRYPTO_ED25519_SCALAR_SIZE];
    memset(r, 0xaau, sizeof(r));
    lh_crypto_ed25519_scalar_reduce(r, w);
    lh_test_check_items_eq(test, r, LH_CRYPTO_ED25519_SCALAR_SIZE, lh_byte_t, 0, 0, 0, 0, 0, 0, 0,
                           0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                           0);
}

lh_void
crypto_ed25519_scalar_mul_add_known_answers(lh_test_t *test)
{
    lh_byte_t r[LH_CRYPTO_ED25519_SCALAR_SIZE] = {0};
    const lh_byte_t a3[LH_CRYPTO_ED25519_SCALAR_SIZE] = {
        0x56, 0x3f, 0x4d, 0xd1, 0x1a, 0x45, 0xfb, 0xd3, 0xe0, 0x5f, 0xab,
        0xdb, 0xab, 0xa6, 0xdc, 0xb5, 0x0f, 0x14, 0x99, 0xc8, 0xe4, 0x0f,
        0x2d, 0x1f, 0xf3, 0x6e, 0xd1, 0xf9, 0xe5, 0xcf, 0xa5, 0x65};
    const lh_byte_t b3[LH_CRYPTO_ED25519_SCALAR_SIZE] = {
        0x69, 0xf7, 0xd8, 0x8a, 0x8a, 0xb9, 0x16, 0xaf, 0xda, 0xe4, 0xa4,
        0x8e, 0xad, 0x8e, 0x53, 0xa6, 0x4f, 0x96, 0x70, 0xc2, 0xf9, 0x39,
        0x3e, 0xe8, 0x8f, 0xb3, 0xa7, 0x8f, 0x44, 0x52, 0x5b, 0xd2};
    const lh_byte_t c3[LH_CRYPTO_ED25519_SCALAR_SIZE] = {
        0x1b, 0x05, 0x81, 0x5a, 0xc9, 0x23, 0xaa, 0xfc, 0x2f, 0x04, 0xb6,
        0x8c, 0x38, 0xed, 0x56, 0xb4, 0x27, 0xc2, 0x45, 0xee, 0xe4, 0x5f,
        0x7a, 0x69, 0x2b, 0x03, 0x27, 0xb3, 0x34, 0x22, 0x16, 0xf5};
    lh_crypto_ed25519_scalar_mul_add(r, a3, b3, c3);
    lh_test_check_items_eq(test, r, LH_CRYPTO_ED25519_SCALAR_SIZE, lh_byte_t, 0xc0, 0x7f, 0x3b,
                           0xfb, 0x3b, 0x28, 0x99, 0xb9, 0x81, 0xf3, 0xe0, 0xda, 0x3a, 0x84, 0x0f,
                           0x81, 0x4c, 0x24, 0x6a, 0xe3, 0x0b, 0xb0, 0xca, 0xa5, 0x25, 0xcd, 0xf5,
                           0x05, 0xf2, 0xb8, 0x44, 0x0d);

    const lh_byte_t a4[LH_CRYPTO_ED25519_SCALAR_SIZE] = {
        0x27, 0x15, 0xe0, 0x9d, 0xa7, 0x3d, 0x20, 0x5d, 0xf2, 0xc6, 0x0e,
        0xb6, 0xa5, 0xb7, 0x5d, 0x96, 0x13, 0x7a, 0xcd, 0x54, 0x03, 0xc3,
        0x5e, 0xc3, 0xa9, 0xbc, 0x63, 0xcf, 0xba, 0x5b, 0x0f, 0x13};
    const lh_byte_t b4[LH_CRYPTO_ED25519_SCALAR_SIZE] = {
        0x71, 0x39, 0x3d, 0x98, 0x48, 0xe8, 0x5d, 0x2d, 0x46, 0x85, 0xdd,
        0xe3, 0x7f, 0x90, 0xca, 0x26, 0x9d, 0x6d, 0xab, 0xd3, 0x8c, 0x60,
        0xe2, 0x6f, 0x66, 0x74, 0x63, 0xb3, 0x1c, 0x52, 0xb9, 0x5f};
    const lh_byte_t c4[LH_CRYPTO_ED25519_SCALAR_SIZE] = {
        0xa9, 0xa2, 0xae, 0x80, 0x63, 0xde, 0xa3, 0x0f, 0xc7, 0x38, 0xb5,
        0xbb, 0xe1, 0x36, 0x65, 0xb4, 0x8d, 0x87, 0x75, 0xf9, 0x18, 0x71,
        0x60, 0x87, 0x93, 0x70, 0xe3, 0x7a, 0x4f, 0x6c, 0xa0, 0x4d};
    /* r may be an input */
    lh_byte_t in_place[LH_CRYPTO_ED25519_SCALAR_SIZE];
    memcpy(in_place, c4, sizeof(in_place));
    lh_crypto_ed25519_scalar_mul_add(in_place, a4, b4, in_place);
    lh_test_check_items_eq(test, in_place, LH_CRYPTO_ED25519_SCALAR_SIZE, lh_byte_t, 0x94, 0x4d,
                           0xf8, 0x22, 0x48, 0x4b, 0x83, 0x83, 0x58, 0xee, 0x2e, 0x3c, 0x55, 0x10,
                           0x9d, 0x6d, 0xe6, 0x37, 0xa5, 0x60, 0xd9, 0x3c, 0xa4, 0x0a, 0x18, 0x49,
                           0x4e, 0x05, 0xec, 0xef, 0x17, 0x03);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(crypto_ed25519_scalar, l_is_the_group_order),
    lh_test_entry_of(crypto_ed25519_scalar, trim_clears_and_sets_the_rfc_8032_bits),
    lh_test_entry_of(crypto_ed25519_scalar, get_bit_reads_little_endian_bits_and_minus_one_is_zero),
    lh_test_entry_of(crypto_ed25519_scalar, is_above_l_is_at_or_above),
    lh_test_entry_of(crypto_ed25519_scalar, remove_l_subtracts_only_at_or_above_l),
    lh_test_entry_of(crypto_ed25519_scalar, multiply_adds_the_product_to_the_lower_half),
    lh_test_entry_of(crypto_ed25519_scalar, reduce_known_answers),
    lh_test_entry_of(crypto_ed25519_scalar, reduce_of_l_is_zero),
    lh_test_entry_of(crypto_ed25519_scalar, mul_add_known_answers),
};

const lh_test_list_t lh_core_crypto_ed25519_scalar_tests = lh_test_list_initializer(entries);
