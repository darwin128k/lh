#include <string.h>

#include <lh/core/str/parse/sllong.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_bool_t
sllong_parse(const char *text, lh_sllong_t *out, lh_sllong_t min, lh_sllong_t max)
{
    return lh_str_ptr_parse_sllong(text, strlen(text), min, max, out);
}

lh_void
str_ptr_parse_sllong_parses_positive_and_negative(lh_test_t *test)
{
    lh_sllong_t value = 0;
    lh_test_check(test, sllong_parse("15169", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check_eq(test, value, 15169);
    lh_test_check(test, sllong_parse("-42", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check_eq(test, value, -42);
}

lh_void
str_ptr_parse_sllong_parses_both_ends_of_the_range(lh_test_t *test)
{
    lh_sllong_t value = 0;
    lh_test_check(test,
                  sllong_parse("9223372036854775807", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check_eq(test, value, LH_SLLONG_T_MAX);
    lh_test_check(test,
                  sllong_parse("-9223372036854775808", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check_eq(test, value, LH_SLLONG_T_MIN);
}

lh_void
str_ptr_parse_sllong_rejects_one_past_either_end(lh_test_t *test)
{
    lh_sllong_t value = 7;
    lh_test_check(test,
                  !sllong_parse("9223372036854775808", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check(test,
                  !sllong_parse("-9223372036854775809", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check_eq(test, value, 7);
}

lh_void
str_ptr_parse_sllong_minus_zero_is_zero(lh_test_t *test)
{
    lh_sllong_t value = 7;
    lh_test_check(test, sllong_parse("-0", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check_eq(test, value, 0);
}

lh_void
str_ptr_parse_sllong_keeps_to_min_and_max(lh_test_t *test)
{
    lh_sllong_t value = 7;
    lh_test_check(test, sllong_parse("10", &value, -10, 10));
    lh_test_check(test, sllong_parse("-10", &value, -10, 10));
    lh_test_check(test, !sllong_parse("11", &value, -10, 10));
    lh_test_check(test, !sllong_parse("-11", &value, -10, 10));
    lh_test_check(test, !sllong_parse("-1", &value, 0, 10));
    lh_test_check(test, !sllong_parse("1", &value, -10, -5));
    lh_test_check_eq(test, value, -10);
}

lh_void
str_ptr_parse_sllong_rejects_malformed_text(lh_test_t *test)
{
    lh_sllong_t value = 7;
    lh_test_check(test, !lh_str_ptr_parse_sllong("", 0, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX, &value));
    lh_test_check(test, !sllong_parse("-", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check(test, !sllong_parse("+1", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check(test, !sllong_parse("--1", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check(test, !sllong_parse("-01", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check(test, !sllong_parse("01", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check(test, !sllong_parse("1e3", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check(test, !sllong_parse(" 1", &value, LH_SLLONG_T_MIN, LH_SLLONG_T_MAX));
    lh_test_check_eq(test, value, 7);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_parse_sllong, parses_positive_and_negative),
    lh_test_entry_of(str_ptr_parse_sllong, parses_both_ends_of_the_range),
    lh_test_entry_of(str_ptr_parse_sllong, rejects_one_past_either_end),
    lh_test_entry_of(str_ptr_parse_sllong, minus_zero_is_zero),
    lh_test_entry_of(str_ptr_parse_sllong, keeps_to_min_and_max),
    lh_test_entry_of(str_ptr_parse_sllong, rejects_malformed_text),
};

const lh_test_list_t lh_core_str_parse_sllong_tests = lh_test_list_initializer(entries);
