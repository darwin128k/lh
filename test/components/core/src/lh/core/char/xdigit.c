#include <lh/core/char/xdigit.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
char_is_xdigit_accepts_hex_digits(lh_test_t *test)
{
    for (lh_char_t c = '0'; c <= '9'; c++)
    {
        lh_test_check(test, lh_char_is_xdigit(c));
    }
    for (lh_char_t c = 'a'; c <= 'f'; c++)
    {
        lh_test_check(test, lh_char_is_xdigit(c));
    }
    for (lh_char_t c = 'A'; c <= 'F'; c++)
    {
        lh_test_check(test, lh_char_is_xdigit(c));
    }
}

lh_void
char_is_xdigit_rejects_non_digits(lh_test_t *test)
{
    lh_test_check(test, !lh_char_is_xdigit('g'));
    lh_test_check(test, !lh_char_is_xdigit('G'));
    lh_test_check(test, !lh_char_is_xdigit('/'));
    lh_test_check(test, !lh_char_is_xdigit(' '));
}

lh_void
char_to_xdigit_converts_mixed_case(lh_test_t *test)
{
    lh_test_check_eq(test, lh_char_to_xdigit('0'), 0);
    lh_test_check_eq(test, lh_char_to_xdigit('9'), 9);
    lh_test_check_eq(test, lh_char_to_xdigit('a'), 10);
    lh_test_check_eq(test, lh_char_to_xdigit('f'), 15);
    lh_test_check_eq(test, lh_char_to_xdigit('A'), 10);
    lh_test_check_eq(test, lh_char_to_xdigit('F'), 15);
}

lh_void
char_from_xdigit_converts_both_cases(lh_test_t *test)
{
    lh_test_check_eq(test, lh_char_from_xdigit(0, lh_bool_false), '0');
    lh_test_check_eq(test, lh_char_from_xdigit(10, lh_bool_false), 'a');
    lh_test_check_eq(test, lh_char_from_xdigit(15, lh_bool_true), 'F');
}

lh_void
char_xdigit_accumulate_builds_value_left_to_right(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_require(test, lh_char_xdigit_accumulate(&value, 0xA));
    lh_test_require(test, lh_char_xdigit_accumulate(&value, 0xB));
    lh_test_check_eq(test, value, 0xABU);
}

lh_void
char_xdigit_accumulate_rejects_overflow(lh_test_t *test)
{
    lh_uint_t value = 4294967295U;
    lh_test_check(test, !lh_char_xdigit_accumulate(&value, 1));
    lh_test_check_eq(test, value, 4294967295U);
}

lh_void
char_is_radix_digit_digits_below_the_base_only(lh_test_t *test)
{
    lh_test_check(test, lh_char_is_radix_digit('1', 2U));
    lh_test_check(test, !lh_char_is_radix_digit('2', 2U));
    lh_test_check(test, lh_char_is_radix_digit('9', 10U));
    lh_test_check(test, !lh_char_is_radix_digit('a', 10U));
    lh_test_check(test, lh_char_is_radix_digit('F', 16U));
    lh_test_check(test, !lh_char_is_radix_digit('g', 16U));
    lh_test_check(test, !lh_char_is_radix_digit(' ', 16U));
}

lh_void
char_digit_accumulate_radix_builds_value_in_base(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_require(test, lh_char_digit_accumulate_radix(&value, 1, 8U));
    lh_test_require(test, lh_char_digit_accumulate_radix(&value, 7, 8U));
    lh_test_check_eq(test, value, 017U);
    value = 4294967295U;
    lh_test_check(test, !lh_char_digit_accumulate_radix(&value, 0, 2U));
    lh_test_check_eq(test, value, 4294967295U);
}

lh_void
char_xdigit_roundtrips(lh_test_t *test)
{
    for (lh_byte_t d = 0; d <= 15; d++)
    {
        lh_test_check_eq(test, lh_char_to_xdigit(lh_char_from_xdigit(d, lh_bool_false)), d);
        lh_test_check_eq(test, lh_char_to_xdigit(lh_char_from_xdigit(d, lh_bool_true)), d);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(char_is_xdigit, accepts_hex_digits),
    lh_test_entry_of(char_is_xdigit, rejects_non_digits),
    lh_test_entry_of(char_to_xdigit, converts_mixed_case),
    lh_test_entry_of(char_from_xdigit, converts_both_cases),
    lh_test_entry_of(char_xdigit_accumulate, builds_value_left_to_right),
    lh_test_entry_of(char_xdigit_accumulate, rejects_overflow),
    lh_test_entry_of(char_is_radix_digit, digits_below_the_base_only),
    lh_test_entry_of(char_digit_accumulate_radix, builds_value_in_base),
    lh_test_entry_of(char_xdigit, roundtrips),
};

const lh_test_list_t lh_core_char_xdigit_tests = lh_test_list_initializer(entries);
