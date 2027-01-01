#include <string.h>

#include <lh/core/crypto/curve25519/field.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* A field element from a small non-negative number. */
lh_crypto_curve25519_field_t
small(lh_u32_t value)
{
    lh_test_block_t s = lh_test_block_from_byte(0u, 32);
    s.data[0] = (lh_byte_t)value;
    s.data[1] = (lh_byte_t)(value >> 8);
    s.data[2] = (lh_byte_t)(value >> 16);
    s.data[3] = (lh_byte_t)(value >> 24);
    lh_crypto_curve25519_field_t f;
    lh_crypto_curve25519_field_from_bytes(&f, s.data);
    return f;
}

lh_test_block_t
encode(const lh_crypto_curve25519_field_t f)
{
    lh_test_block_t s = lh_test_block_from_byte(0u, 32);
    lh_crypto_curve25519_field_to_bytes(s.data, &f);
    return s;
}

/* Deterministic "random" canonical encodings: xorshift bytes, top bit cleared
   (a value at or above 2^255 - 19 has probability 2^-250). */
lh_test_block_t
pseudo_random(lh_u32_t seed)
{
    lh_test_block_t s = lh_test_block_from_byte(0u, 32);
    lh_u32_t x = seed * 2654435761u + 1u;
    for (lh_usize_t i = 0; i < s.size; ++i)
    {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        s.data[i] = (lh_byte_t)x;
    }
    s.data[31] &= 0x7fu;
    return s;
}

lh_crypto_curve25519_field_t
decode(const lh_test_block_t s)
{
    lh_crypto_curve25519_field_t f;
    lh_crypto_curve25519_field_from_bytes(&f, s.data);
    return f;
}

lh_void
crypto_curve25519_field_canonical_encodings_round_trip(lh_test_t *test)
{
    for (lh_u32_t seed = 0; seed < 64; ++seed)
    {
        const lh_test_block_t s = pseudo_random(seed);
        lh_test_at(test, seed);
        lh_test_check_block_eq(test, encode(decode(s)), s);
    }
}

lh_void
crypto_curve25519_field_the_prime_reduces_to_zero_and_the_top_bit_is_ignored(lh_test_t *test)
{
    lh_test_block_t p = lh_test_block_from_byte(0xffu, 32);
    p.data[0] = 0xedu;
    p.data[31] = 0x7fu;
    lh_test_check_block_eq(test, encode(decode(p)), lh_test_block_from_byte(0u, 32));
    lh_test_block_t one_with_top_bit = lh_test_block_from_byte(0u, 32);
    one_with_top_bit.data[0] = 1u;
    one_with_top_bit.data[31] = 0x80u;
    lh_test_check_block_eq(test, encode(decode(one_with_top_bit)), encode(small(1)));
}

lh_void
crypto_curve25519_field_zero_and_one(lh_test_t *test)
{
    lh_crypto_curve25519_field_t f;
    lh_crypto_curve25519_field_zero(&f);
    lh_test_check_block_eq(test, encode(f), lh_test_block_from_byte(0u, 32));
    lh_crypto_curve25519_field_one(&f);
    lh_test_check_block_eq(test, encode(f), encode(small(1)));
}

lh_void
crypto_curve25519_field_add_sub_neg(lh_test_t *test)
{
    const lh_crypto_curve25519_field_t a = decode(pseudo_random(1));
    const lh_crypto_curve25519_field_t b = decode(pseudo_random(2));
    lh_crypto_curve25519_field_t sum;
    lh_crypto_curve25519_field_add(&sum, &a, &b);
    lh_crypto_curve25519_field_t back;
    lh_crypto_curve25519_field_sub(&back, &sum, &b);
    lh_test_check_block_eq(test, encode(back), encode(a));
    lh_crypto_curve25519_field_t minus;
    lh_crypto_curve25519_field_neg(&minus, &a);
    lh_crypto_curve25519_field_add(&sum, &a, &minus);
    lh_test_check_block_eq(test, encode(sum), lh_test_block_from_byte(0u, 32));
}

lh_void
crypto_curve25519_field_small_products(lh_test_t *test)
{
    const lh_crypto_curve25519_field_t two = small(2);
    const lh_crypto_curve25519_field_t three = small(3);
    lh_crypto_curve25519_field_t h;
    lh_crypto_curve25519_field_mul(&h, &two, &three);
    lh_test_check_block_eq(test, encode(h), encode(small(6)));
    lh_crypto_curve25519_field_mul_small(&h, &three, 121666);
    lh_test_check_block_eq(test, encode(h), encode(small(3u * 121666u)));
    lh_crypto_curve25519_field_square(&h, &three);
    lh_test_check_block_eq(test, encode(h), encode(small(9)));
}

lh_void
crypto_curve25519_field_square_is_mul_by_itself_and_mul_commutes(lh_test_t *test)
{
    for (lh_u32_t seed = 10; seed < 30; ++seed)
    {
        const lh_crypto_curve25519_field_t a = decode(pseudo_random(seed));
        const lh_crypto_curve25519_field_t b = decode(pseudo_random(seed + 100));
        lh_crypto_curve25519_field_t sq;
        lh_crypto_curve25519_field_t aa;
        lh_crypto_curve25519_field_square(&sq, &a);
        lh_crypto_curve25519_field_mul(&aa, &a, &a);
        lh_test_check_block_eq(test, encode(sq), encode(aa));
        lh_crypto_curve25519_field_t ab;
        lh_crypto_curve25519_field_t ba;
        lh_crypto_curve25519_field_mul(&ab, &a, &b);
        lh_crypto_curve25519_field_mul(&ba, &b, &a);
        lh_test_check_block_eq(test, encode(ab), encode(ba));
    }
}

lh_void
crypto_curve25519_field_an_element_times_its_inverse_is_one(lh_test_t *test)
{
    for (lh_u32_t seed = 40; seed < 60; ++seed)
    {
        const lh_crypto_curve25519_field_t a = decode(pseudo_random(seed));
        lh_crypto_curve25519_field_t inv;
        lh_crypto_curve25519_field_invert(&inv, &a);
        lh_crypto_curve25519_field_t one;
        lh_crypto_curve25519_field_mul(&one, &a, &inv);
        lh_test_at(test, seed);
        lh_test_check_block_eq(test, encode(one), encode(small(1)));
    }
    lh_crypto_curve25519_field_t zero;
    lh_crypto_curve25519_field_zero(&zero);
    lh_crypto_curve25519_field_t inv;
    lh_crypto_curve25519_field_invert(&inv, &zero);
    lh_test_check_block_eq(test, encode(inv), lh_test_block_from_byte(0u, 32));
}

lh_void
crypto_curve25519_field_sqrt_m1_squares_to_minus_one(lh_test_t *test)
{
    lh_crypto_curve25519_field_t sq;
    lh_crypto_curve25519_field_square(&sq, lh_crypto_curve25519_field_get_sqrt_m1());
    lh_crypto_curve25519_field_t minus_one = small(1);
    lh_crypto_curve25519_field_neg(&minus_one, &minus_one);
    lh_test_check(test, lh_crypto_curve25519_field_is_equal(&sq, &minus_one));
}

lh_void
crypto_curve25519_field_invsqrt_of_a_square(lh_test_t *test)
{
    for (lh_u32_t seed = 70; seed < 80; ++seed)
    {
        const lh_crypto_curve25519_field_t a = decode(pseudo_random(seed));
        lh_crypto_curve25519_field_t x;
        lh_crypto_curve25519_field_square(&x, &a);
        lh_crypto_curve25519_field_t isr;
        lh_test_check(test, lh_crypto_curve25519_field_invsqrt(&isr, &x));
        /* isr^2 * x = 1 */
        lh_crypto_curve25519_field_t check;
        lh_crypto_curve25519_field_square(&check, &isr);
        lh_crypto_curve25519_field_mul(&check, &check, &x);
        lh_test_at(test, seed);
        lh_test_check_block_eq(test, encode(check), encode(small(1)));
    }
}

lh_void
crypto_curve25519_field_invsqrt_of_a_non_square_and_of_zero(lh_test_t *test)
{
    /* 2 is not a square modulo 2^255 - 19 (the prime is 5 modulo 8). */
    const lh_crypto_curve25519_field_t two = small(2);
    lh_crypto_curve25519_field_t isr;
    lh_test_check(test, !lh_crypto_curve25519_field_invsqrt(&isr, &two));
    /* isr^2 * 2 = sqrt(-1) */
    lh_crypto_curve25519_field_t check;
    lh_crypto_curve25519_field_square(&check, &isr);
    lh_crypto_curve25519_field_mul(&check, &check, &two);
    lh_test_check(test, lh_crypto_curve25519_field_is_equal(
                            &check, lh_crypto_curve25519_field_get_sqrt_m1()));

    lh_crypto_curve25519_field_t zero;
    lh_crypto_curve25519_field_zero(&zero);
    lh_test_check(test, lh_crypto_curve25519_field_invsqrt(&isr, &zero));
    lh_test_check_block_eq(test, encode(isr), lh_test_block_from_byte(0u, 32));
}

lh_void
crypto_curve25519_field_parity_is_of_the_canonical_value(lh_test_t *test)
{
    const lh_crypto_curve25519_field_t one = small(1);
    const lh_crypto_curve25519_field_t two = small(2);

    lh_test_check(test, lh_crypto_curve25519_field_is_odd(&one));
    lh_test_check(test, !lh_crypto_curve25519_field_is_odd(&two));
    /* -1 is p - 1: even. */
    lh_crypto_curve25519_field_t minus_one = small(1);
    lh_crypto_curve25519_field_neg(&minus_one, &minus_one);
    lh_test_check(test, !lh_crypto_curve25519_field_is_odd(&minus_one));
}

lh_void
crypto_curve25519_field_conditional_swap_and_copy(lh_test_t *test)
{
    lh_crypto_curve25519_field_t f = small(5);
    lh_crypto_curve25519_field_t g = small(7);
    lh_crypto_curve25519_field_cswap(&f, &g, 0);
    lh_test_check_block_eq(test, encode(f), encode(small(5)));
    lh_crypto_curve25519_field_cswap(&f, &g, 1);
    lh_test_check_block_eq(test, encode(f), encode(small(7)));
    lh_test_check_block_eq(test, encode(g), encode(small(5)));
    lh_crypto_curve25519_field_ccopy(&f, &g, 0);
    lh_test_check_block_eq(test, encode(f), encode(small(7)));
    lh_crypto_curve25519_field_ccopy(&f, &g, 1);
    lh_test_check_block_eq(test, encode(f), encode(small(5)));
    lh_crypto_curve25519_field_t h;
    lh_crypto_curve25519_field_assign(&h, &f);
    lh_test_check(test, lh_crypto_curve25519_field_is_equal(&h, &f));
    const lh_crypto_curve25519_field_t six = small(6);
    lh_test_check(test, !lh_crypto_curve25519_field_is_equal(&h, &six));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(crypto_curve25519_field, canonical_encodings_round_trip),
    lh_test_entry_of(crypto_curve25519_field, the_prime_reduces_to_zero_and_the_top_bit_is_ignored),
    lh_test_entry_of(crypto_curve25519_field, zero_and_one),
    lh_test_entry_of(crypto_curve25519_field, add_sub_neg),
    lh_test_entry_of(crypto_curve25519_field, small_products),
    lh_test_entry_of(crypto_curve25519_field, square_is_mul_by_itself_and_mul_commutes),
    lh_test_entry_of(crypto_curve25519_field, an_element_times_its_inverse_is_one),
    lh_test_entry_of(crypto_curve25519_field, sqrt_m1_squares_to_minus_one),
    lh_test_entry_of(crypto_curve25519_field, invsqrt_of_a_square),
    lh_test_entry_of(crypto_curve25519_field, invsqrt_of_a_non_square_and_of_zero),
    lh_test_entry_of(crypto_curve25519_field, parity_is_of_the_canonical_value),
    lh_test_entry_of(crypto_curve25519_field, conditional_swap_and_copy),
};

const lh_test_list_t lh_core_crypto_curve25519_field_tests = lh_test_list_initializer(entries);
