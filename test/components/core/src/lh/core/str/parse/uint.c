#include <lh/core/numeric/limits.h>
#include <lh/core/str/parse/uint.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
str_ptr_parse_uint_parses_single_digit(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, lh_str_ptr_parse_uint("7", 1, 255U, &value));
    lh_test_check_eq(test, value, 7U);
}

lh_void
str_ptr_parse_uint_parses_multi_digit(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, lh_str_ptr_parse_uint("255", 3, 255U, &value));
    lh_test_check_eq(test, value, 255U);
}

lh_void
str_ptr_parse_uint_parses_lone_zero(lh_test_t *test)
{
    lh_uint_t value = 123U;
    lh_test_check(test, lh_str_ptr_parse_uint("0", 1, 255U, &value));
    lh_test_check_eq(test, value, 0U);
}

lh_void
str_ptr_parse_uint_rejects_empty_input(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, !lh_str_ptr_parse_uint("", 0, 255U, &value));
}

lh_void
str_ptr_parse_uint_rejects_leading_zero(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, !lh_str_ptr_parse_uint("080", 3, 255U, &value));
}

lh_void
str_ptr_parse_uint_digits_allows_leading_zero(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, lh_str_ptr_parse_uint_digits("09", 2, 255U, &value));
    lh_test_check_eq(test, value, 9U);
}

lh_void
str_ptr_parse_uint_rejects_value_above_max(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, !lh_str_ptr_parse_uint("256", 3, 255U, &value));
}

lh_void
str_ptr_parse_uint_rejects_non_digit(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, !lh_str_ptr_parse_uint("12a", 3, 255U, &value));
}

lh_void
str_ptr_parse_uint_rejects_overflow_of_underlying_type(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, !lh_str_ptr_parse_uint("99999999999999999999", 20, 255U, &value));
}

lh_void
str_ptr_parse_uint_accepts_full_uint_range_with_max_as_type_limit(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, lh_str_ptr_parse_uint("4294967295", 10, 4294967295U, &value));
    lh_test_check_eq(test, value, 4294967295U);
}

lh_void
str_ptr_parse_uint_prefix_stops_at_first_non_digit(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check_eq(test, lh_str_ptr_parse_uint_prefix("8080/tcp", 8, 65535U, &value), 4u);
    lh_test_check_eq(test, value, 8080u);
}

lh_void
str_ptr_parse_uint_prefix_whole_buffer_and_size_limit(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check_eq(test, lh_str_ptr_parse_uint_prefix("123", 3, LH_UINT_T_MAX, &value), 3u);
    lh_test_check_eq(test, value, 123u);
    lh_test_check_eq(test, lh_str_ptr_parse_uint_prefix("12345", 2, LH_UINT_T_MAX, &value), 2u);
    lh_test_check_eq(test, value, 12u);
}

lh_void
str_ptr_parse_uint_prefix_failures_return_zero_and_keep_out(lh_test_t *test)
{
    lh_uint_t value = 77;
    lh_test_check_eq(test, lh_str_ptr_parse_uint_prefix("x1", 2, LH_UINT_T_MAX, &value), 0u);
    lh_test_check_eq(test, lh_str_ptr_parse_uint_prefix("", 0, LH_UINT_T_MAX, &value), 0u);
    lh_test_check_eq(test, lh_str_ptr_parse_uint_prefix("007", 3, LH_UINT_T_MAX, &value), 0u);
    lh_test_check_eq(test, lh_str_ptr_parse_uint_prefix("300;", 4, 255U, &value), 0u);
    lh_test_check_eq(test, value, 77u);
}

lh_void
str_ptr_parse_uint_prefix_single_zero_is_fine(lh_test_t *test)
{
    lh_uint_t value = 77;
    lh_test_check_eq(test, lh_str_ptr_parse_uint_prefix("0x", 2, LH_UINT_T_MAX, &value), 1u);
    lh_test_check_eq(test, value, 0u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_parse_uint, parses_single_digit),
    lh_test_entry_of(str_ptr_parse_uint, parses_multi_digit),
    lh_test_entry_of(str_ptr_parse_uint, parses_lone_zero),
    lh_test_entry_of(str_ptr_parse_uint, rejects_empty_input),
    lh_test_entry_of(str_ptr_parse_uint, rejects_leading_zero),
    lh_test_entry_of(str_ptr_parse_uint_digits, allows_leading_zero),
    lh_test_entry_of(str_ptr_parse_uint, rejects_value_above_max),
    lh_test_entry_of(str_ptr_parse_uint, rejects_non_digit),
    lh_test_entry_of(str_ptr_parse_uint, rejects_overflow_of_underlying_type),
    lh_test_entry_of(str_ptr_parse_uint, accepts_full_uint_range_with_max_as_type_limit),
    lh_test_entry_of(str_ptr_parse_uint_prefix, stops_at_first_non_digit),
    lh_test_entry_of(str_ptr_parse_uint_prefix, whole_buffer_and_size_limit),
    lh_test_entry_of(str_ptr_parse_uint_prefix, failures_return_zero_and_keep_out),
    lh_test_entry_of(str_ptr_parse_uint_prefix, single_zero_is_fine),
};

const lh_test_list_t lh_core_str_parse_uint_tests = lh_test_list_initializer(entries);
