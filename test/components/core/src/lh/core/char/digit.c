#include <lh/core/char/digit.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
char_is_digit_accepts_decimal_digits(lh_test_t *test)
{
    for (lh_char_t c = '0'; c <= '9'; c++)
    {
        lh_test_check(test, lh_char_is_digit(c));
    }
}

lh_void
char_is_digit_rejects_non_digits(lh_test_t *test)
{
    lh_test_check(test, !lh_char_is_digit('a'));
    lh_test_check(test, !lh_char_is_digit('/'));
    lh_test_check(test, !lh_char_is_digit(':'));
    lh_test_check(test, !lh_char_is_digit(' '));
}

lh_void
char_to_digit_converts_all_digits(lh_test_t *test)
{
    lh_test_check_eq(test, lh_char_to_digit('0'), 0);
    lh_test_check_eq(test, lh_char_to_digit('5'), 5);
    lh_test_check_eq(test, lh_char_to_digit('9'), 9);
}

lh_void
char_from_digit_converts_all_values(lh_test_t *test)
{
    lh_test_check_eq(test, lh_char_from_digit(0), '0');
    lh_test_check_eq(test, lh_char_from_digit(5), '5');
    lh_test_check_eq(test, lh_char_from_digit(9), '9');
}

lh_void
char_digit_accumulate_builds_value_left_to_right(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_require(test, lh_char_digit_accumulate(&value, 1));
    lh_test_require(test, lh_char_digit_accumulate(&value, 2));
    lh_test_require(test, lh_char_digit_accumulate(&value, 3));
    lh_test_check_eq(test, value, 123U);
}

lh_void
char_digit_accumulate_rejects_overflow(lh_test_t *test)
{
    lh_uint_t value = 4294967295U; /* LH_U32_T_MAX */
    lh_test_check(test, !lh_char_digit_accumulate(&value, 1));
    lh_test_check_eq(test, value, 4294967295U); /* unchanged on overflow */
}

lh_void
char_digit_accumulate_ullong_radix_builds_value_left_to_right(lh_test_t *test)
{
    lh_ullong_t value = 0;
    lh_test_require(test, lh_char_digit_accumulate_radix_ullong(&value, 1, 16U));
    lh_test_require(test, lh_char_digit_accumulate_radix_ullong(&value, 15, 16U));
    lh_test_check_eq(test, value, 31U);
}

lh_void
char_digit_accumulate_ullong_radix_rejects_overflow(lh_test_t *test)
{
    lh_ullong_t value = 18446744073709551615ULL; /* LH_U64_T_MAX */
    lh_test_check(test, !lh_char_digit_accumulate_radix_ullong(&value, 1, 10U));
    lh_test_check_eq(test, value, 18446744073709551615ULL); /* unchanged on overflow */
}

lh_void
char_digit_extract_pulls_digits_right_to_left(lh_test_t *test)
{
    lh_uint_t value = 123U;
    lh_test_check_eq(test, lh_char_digit_extract(&value, 10U), 3U);
    lh_test_check_eq(test, value, 12U);
    lh_test_check_eq(test, lh_char_digit_extract(&value, 10U), 2U);
    lh_test_check_eq(test, value, 1U);
    lh_test_check_eq(test, lh_char_digit_extract(&value, 10U), 1U);
    lh_test_check_eq(test, value, 0U);
}

lh_void
char_digit_extract_is_inverse_of_accumulate(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_char_digit_accumulate(&value, 7);
    lh_char_digit_accumulate(&value, 8);
    lh_test_check_eq(test, lh_char_digit_extract(&value, 10U), 8U);
    lh_test_check_eq(test, lh_char_digit_extract(&value, 10U), 7U);
}

lh_void
char_digit_roundtrips(lh_test_t *test)
{
    for (lh_byte_t d = 0; d <= 9; d++)
    {
        lh_test_check_eq(test, lh_char_to_digit(lh_char_from_digit(d)), d);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(char_is_digit, accepts_decimal_digits),
    lh_test_entry_of(char_is_digit, rejects_non_digits),
    lh_test_entry_of(char_to_digit, converts_all_digits),
    lh_test_entry_of(char_from_digit, converts_all_values),
    lh_test_entry_of(char_digit_accumulate, builds_value_left_to_right),
    lh_test_entry_of(char_digit_accumulate, rejects_overflow),
    lh_test_entry_of(char_digit_accumulate_ullong_radix, builds_value_left_to_right),
    lh_test_entry_of(char_digit_accumulate_ullong_radix, rejects_overflow),
    lh_test_entry_of(char_digit_extract, pulls_digits_right_to_left),
    lh_test_entry_of(char_digit_extract, is_inverse_of_accumulate),
    lh_test_entry_of(char_digit, roundtrips),
};

const lh_test_list_t lh_core_char_digit_tests = lh_test_list_initializer(entries);
