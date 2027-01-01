#include <lh/core/numeric/limits.h>
#include <lh/core/str/parse/hex.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
str_ptr_parse_hex_parses_single_digit(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, lh_str_ptr_parse_hex("a", 1, 255U, &value));
    lh_test_check_eq(test, value, 10U);
}

lh_void
str_ptr_parse_hex_parses_mixed_case_and_leading_zeros(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, lh_str_ptr_parse_hex("00FF", 4, 255U, &value));
    lh_test_check_eq(test, value, 255U);
}

lh_void
str_ptr_parse_hex_parses_uppercase(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, lh_str_ptr_parse_hex("DEAD", 4, 0xFFFFU, &value));
    lh_test_check_eq(test, value, 0xDEADU);
}

lh_void
str_ptr_parse_hex_rejects_empty_input(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, !lh_str_ptr_parse_hex("", 0, 255U, &value));
}

lh_void
str_ptr_parse_hex_rejects_value_above_max(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, !lh_str_ptr_parse_hex("100", 3, 255U, &value));
}

lh_void
str_ptr_parse_hex_rejects_non_digit(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, !lh_str_ptr_parse_hex("12g", 3, 255U, &value));
}

lh_void
str_ptr_parse_hex_rejects_overflow_of_underlying_type(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, !lh_str_ptr_parse_hex("100000000", 9, 0xFFFFFFFFU, &value));
}

lh_void
str_ptr_parse_hex_accepts_full_uint_range(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, lh_str_ptr_parse_hex("FFFFFFFF", 8, 0xFFFFFFFFU, &value));
    lh_test_check_eq(test, value, 0xFFFFFFFFU);
}

lh_void
str_ptr_parse_hex_prefix_stops_at_first_non_hex_digit(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check_eq(test, lh_str_ptr_parse_hex_prefix("ff;", 3, LH_UINT_T_MAX, &value), 2u);
    lh_test_check_eq(test, value, 255u);
}

lh_void
str_ptr_parse_hex_prefix_leading_zeros_and_mixed_case(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check_eq(test, lh_str_ptr_parse_hex_prefix("00Ab", 4, LH_UINT_T_MAX, &value), 4u);
    lh_test_check_eq(test, value, 0xABu);
}

lh_void
str_ptr_parse_hex_prefix_failures_return_zero_and_keep_out(lh_test_t *test)
{
    lh_uint_t value = 77;
    lh_test_check_eq(test, lh_str_ptr_parse_hex_prefix("g1", 2, LH_UINT_T_MAX, &value), 0u);
    lh_test_check_eq(test, lh_str_ptr_parse_hex_prefix("100", 3, 0xFFU, &value), 0u);
    lh_test_check_eq(test, value, 77u);
}

lh_void
str_ptr_parse_hex_bytes_parses_two_digits_per_byte(lh_test_t *test)
{
    lh_byte_t bytes[4] = {0U, 0U, 0U, 0U};
    lh_test_check(test, lh_str_ptr_parse_hex_bytes("00ff10a0", 8, bytes, sizeof bytes));
    lh_test_check_eq(test, bytes[0], 0x00U);
    lh_test_check_eq(test, bytes[1], 0xffU);
    lh_test_check_eq(test, bytes[2], 0x10U);
    lh_test_check_eq(test, bytes[3], 0xa0U);
}

lh_void
str_ptr_parse_hex_bytes_accepts_mixed_case(lh_test_t *test)
{
    lh_byte_t bytes[2] = {0U, 0U};
    lh_test_check(test, lh_str_ptr_parse_hex_bytes("DeAd", 4, bytes, sizeof bytes));
    lh_test_check_eq(test, bytes[0], 0xdeU);
    lh_test_check_eq(test, bytes[1], 0xadU);
}

lh_void
str_ptr_parse_hex_bytes_leaves_the_rest_of_the_text_alone(lh_test_t *test)
{
    lh_byte_t bytes[1] = {0U};
    lh_test_check(test, lh_str_ptr_parse_hex_bytes("ab;", 3, bytes, sizeof bytes));
    lh_test_check_eq(test, bytes[0], 0xabU);
}

lh_void
str_ptr_parse_hex_bytes_rejects_text_that_is_too_short(lh_test_t *test)
{
    lh_byte_t bytes[2] = {7U, 8U};
    lh_test_check(test, !lh_str_ptr_parse_hex_bytes("ab", 2, bytes, sizeof bytes));
    lh_test_check_eq(test, bytes[0], 7U);
    lh_test_check_eq(test, bytes[1], 8U);
}

lh_void
str_ptr_parse_hex_bytes_rejects_a_character_that_is_not_a_hex_digit(lh_test_t *test)
{
    lh_byte_t bytes[2] = {7U, 8U};
    lh_test_check(test, !lh_str_ptr_parse_hex_bytes("az", 2, bytes, sizeof bytes));
    lh_test_check_eq(test, bytes[0], 7U);
    lh_test_check_eq(test, bytes[1], 8U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_parse_hex, parses_single_digit),
    lh_test_entry_of(str_ptr_parse_hex, parses_mixed_case_and_leading_zeros),
    lh_test_entry_of(str_ptr_parse_hex, parses_uppercase),
    lh_test_entry_of(str_ptr_parse_hex, rejects_empty_input),
    lh_test_entry_of(str_ptr_parse_hex, rejects_value_above_max),
    lh_test_entry_of(str_ptr_parse_hex, rejects_non_digit),
    lh_test_entry_of(str_ptr_parse_hex, rejects_overflow_of_underlying_type),
    lh_test_entry_of(str_ptr_parse_hex, accepts_full_uint_range),
    lh_test_entry_of(str_ptr_parse_hex_prefix, stops_at_first_non_hex_digit),
    lh_test_entry_of(str_ptr_parse_hex_prefix, leading_zeros_and_mixed_case),
    lh_test_entry_of(str_ptr_parse_hex_prefix, failures_return_zero_and_keep_out),
    lh_test_entry_of(str_ptr_parse_hex_bytes, parses_two_digits_per_byte),
    lh_test_entry_of(str_ptr_parse_hex_bytes, accepts_mixed_case),
    lh_test_entry_of(str_ptr_parse_hex_bytes, leaves_the_rest_of_the_text_alone),
    lh_test_entry_of(str_ptr_parse_hex_bytes, rejects_text_that_is_too_short),
    lh_test_entry_of(str_ptr_parse_hex_bytes, rejects_a_character_that_is_not_a_hex_digit),
};

const lh_test_list_t lh_core_str_parse_hex_tests = lh_test_list_initializer(entries);
