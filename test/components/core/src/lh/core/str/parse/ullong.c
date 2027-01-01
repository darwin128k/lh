#include <string.h>

#include <lh/core/str/parse/ullong.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_bool_t
ullong_parse(const char *text, lh_ullong_t max, lh_ullong_t *out)
{
    return lh_str_ptr_parse_ullong(text, strlen(text), max, out);
}

lh_void
str_ptr_parse_ullong_parses_past_32_bits(lh_test_t *test)
{
    lh_ullong_t value = 0U;
    lh_test_check(test, ullong_parse("4294967296", ~0ULL, &value));
    lh_test_check_eq(test, value, 4294967296ULL);
}

lh_void
str_ptr_parse_ullong_parses_the_largest_value(lh_test_t *test)
{
    lh_ullong_t value = 0U;
    lh_test_check(test, ullong_parse("18446744073709551615", ~0ULL, &value));
    lh_test_check_eq(test, value, ~0ULL);
}

lh_void
str_ptr_parse_ullong_rejects_one_past_the_largest_value(lh_test_t *test)
{
    lh_ullong_t value = 7U;
    lh_test_check(test, !ullong_parse("18446744073709551616", ~0ULL, &value));
    lh_test_check(test, !ullong_parse("99999999999999999999", ~0ULL, &value));
    lh_test_check_eq(test, value, 7U);
}

lh_void
str_ptr_parse_ullong_rejects_above_max(lh_test_t *test)
{
    lh_ullong_t value = 7U;
    lh_test_check(test, !ullong_parse("256", 255U, &value));
    lh_test_check_eq(test, value, 7U);
}

lh_void
str_ptr_parse_ullong_parses_lone_zero_but_not_padding(lh_test_t *test)
{
    lh_ullong_t value = 7U;
    lh_test_check(test, ullong_parse("0", ~0ULL, &value));
    lh_test_check_eq(test, value, 0U);
    lh_test_check(test, !ullong_parse("007", ~0ULL, &value));
}

lh_void
str_ptr_parse_ullong_digits_accepts_padding(lh_test_t *test)
{
    lh_ullong_t value = 0U;
    lh_test_check(test, lh_str_ptr_parse_ullong_digits("007", 3, ~0ULL, &value));
    lh_test_check_eq(test, value, 7U);
}

lh_void
str_ptr_parse_ullong_rejects_empty_sign_and_trailing_text(lh_test_t *test)
{
    lh_ullong_t value = 7U;
    lh_test_check(test, !lh_str_ptr_parse_ullong("", 0, ~0ULL, &value));
    lh_test_check(test, !ullong_parse("-1", ~0ULL, &value));
    lh_test_check(test, !ullong_parse("+1", ~0ULL, &value));
    lh_test_check(test, !ullong_parse("12x", ~0ULL, &value));
    lh_test_check(test, !ullong_parse("1.0", ~0ULL, &value));
    lh_test_check_eq(test, value, 7U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_parse_ullong, parses_past_32_bits),
    lh_test_entry_of(str_ptr_parse_ullong, parses_the_largest_value),
    lh_test_entry_of(str_ptr_parse_ullong, rejects_one_past_the_largest_value),
    lh_test_entry_of(str_ptr_parse_ullong, rejects_above_max),
    lh_test_entry_of(str_ptr_parse_ullong, parses_lone_zero_but_not_padding),
    lh_test_entry_of(str_ptr_parse_ullong, digits_accepts_padding),
    lh_test_entry_of(str_ptr_parse_ullong, rejects_empty_sign_and_trailing_text),
};

const lh_test_list_t lh_core_str_parse_ullong_tests = lh_test_list_initializer(entries);
