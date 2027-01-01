#include <lh/core/numeric/limits.h>
#include <lh/core/str/parse/radix.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
str_ptr_count_radix_digits_stops_at_first_non_digit_of_base(lh_test_t *test)
{
    lh_test_check_eq(test, lh_str_ptr_count_radix_digits("1012", 4, 2U), 3U);
    lh_test_check_eq(test, lh_str_ptr_count_radix_digits("09af;", 5, 10U), 2U);
    lh_test_check_eq(test, lh_str_ptr_count_radix_digits("09af;", 5, 16U), 4U);
    lh_test_check_eq(test, lh_str_ptr_count_radix_digits("x", 1, 16U), 0U);
    lh_test_check_eq(test, lh_str_ptr_count_radix_digits("ff", 1, 16U), 1U);
}

lh_void
str_ptr_parse_radix_parses_in_each_base(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, lh_str_ptr_parse_radix("101", 3, 2U, LH_UINT_T_MAX, &value));
    lh_test_check_eq(test, value, 5U);
    lh_test_check(test, lh_str_ptr_parse_radix("777", 3, 8U, LH_UINT_T_MAX, &value));
    lh_test_check_eq(test, value, 511U);
    lh_test_check(test, lh_str_ptr_parse_radix("0042", 4, 10U, LH_UINT_T_MAX, &value));
    lh_test_check_eq(test, value, 42U);
    lh_test_check(test, lh_str_ptr_parse_radix("FfFf", 4, 16U, LH_UINT_T_MAX, &value));
    lh_test_check_eq(test, value, 0xFFFFU);
}

lh_void
str_ptr_parse_radix_rejects_digits_above_base_and_leaves_out(lh_test_t *test)
{
    lh_uint_t value = 7U;
    lh_test_check(test, !lh_str_ptr_parse_radix("12", 2, 2U, LH_UINT_T_MAX, &value));
    lh_test_check(test, !lh_str_ptr_parse_radix("1a", 2, 10U, LH_UINT_T_MAX, &value));
    lh_test_check(test, !lh_str_ptr_parse_radix("", 0, 10U, LH_UINT_T_MAX, &value));
    lh_test_check_eq(test, value, 7U);
}

lh_void
str_ptr_parse_radix_rejects_above_max_and_overflow(lh_test_t *test)
{
    lh_uint_t value = 0;
    lh_test_check(test, !lh_str_ptr_parse_radix("256", 3, 10U, 255U, &value));
    lh_test_check(test, !lh_str_ptr_parse_radix("100000000", 9, 16U, LH_UINT_T_MAX, &value));
    lh_test_check(test, lh_str_ptr_parse_radix("ffffffff", 8, 16U, LH_UINT_T_MAX, &value));
    lh_test_check_eq(test, value, LH_UINT_T_MAX);
}

lh_void
str_ptr_parse_radix_ullong_parses_in_each_base(lh_test_t *test)
{
    lh_ullong_t value = 0;
    lh_test_check(test, lh_str_ptr_parse_radix_ullong("101", 3, 2U, LH_ULLONG_T_MAX, &value));
    lh_test_check_eq(test, value, 5U);
    lh_test_check(test, lh_str_ptr_parse_radix_ullong("777", 3, 8U, LH_ULLONG_T_MAX, &value));
    lh_test_check_eq(test, value, 511U);
    lh_test_check(test, lh_str_ptr_parse_radix_ullong("ffffffff", 8, 16U, LH_ULLONG_T_MAX, &value));
    lh_test_check_eq(test, value, 4294967295ULL);
}

lh_void
str_ptr_parse_radix_ullong_reads_a_value_above_uint32(lh_test_t *test)
{
    lh_ullong_t value = 0;
    lh_test_check(test,
                  lh_str_ptr_parse_radix_ullong("100000000", 9, 16U, LH_ULLONG_T_MAX, &value));
    lh_test_check_eq(test, value, 4294967296ULL);
    lh_test_check(
        test, lh_str_ptr_parse_radix_ullong("ffffffffffffffff", 16, 16U, LH_ULLONG_T_MAX, &value));
    lh_test_check_eq(test, value, 18446744073709551615ULL);
}

lh_void
str_ptr_parse_radix_ullong_rejects_digits_above_base_and_leaves_out(lh_test_t *test)
{
    lh_ullong_t value = 7U;
    lh_test_check(test, !lh_str_ptr_parse_radix_ullong("12", 2, 2U, LH_ULLONG_T_MAX, &value));
    lh_test_check(test, !lh_str_ptr_parse_radix_ullong("1a", 2, 10U, LH_ULLONG_T_MAX, &value));
    lh_test_check(test, !lh_str_ptr_parse_radix_ullong("", 0, 10U, LH_ULLONG_T_MAX, &value));
    lh_test_check_eq(test, value, 7U);
}

lh_void
str_ptr_parse_radix_ullong_rejects_above_max_and_overflow(lh_test_t *test)
{
    lh_ullong_t value = 0;
    lh_test_check(test, !lh_str_ptr_parse_radix_ullong("256", 3, 10U, 255U, &value));
    lh_test_check(test, !lh_str_ptr_parse_radix_ullong("10000000000000000", 17, 16U,
                                                       LH_ULLONG_T_MAX, &value));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_count_radix_digits, stops_at_first_non_digit_of_base),
    lh_test_entry_of(str_ptr_parse_radix, parses_in_each_base),
    lh_test_entry_of(str_ptr_parse_radix, rejects_digits_above_base_and_leaves_out),
    lh_test_entry_of(str_ptr_parse_radix, rejects_above_max_and_overflow),
    lh_test_entry_of(str_ptr_parse_radix_ullong, parses_in_each_base),
    lh_test_entry_of(str_ptr_parse_radix_ullong, reads_a_value_above_uint32),
    lh_test_entry_of(str_ptr_parse_radix_ullong, rejects_digits_above_base_and_leaves_out),
    lh_test_entry_of(str_ptr_parse_radix_ullong, rejects_above_max_and_overflow),
};

const lh_test_list_t lh_core_str_parse_radix_tests = lh_test_list_initializer(entries);
