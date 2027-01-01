#include <lh/core/time.h>
#include <lh/core/time/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
time_parse_padded(lh_test_t *test)
{
    lh_time_t t = {0};
    lh_test_require_eq(test, lh_time_parse("09:05:00", 8, &t), lh_bool_true);
    lh_test_check_eq(test, lh_time_get_hour(&t), 9);
    lh_test_check_eq(test, lh_time_get_minute(&t), 5);
    lh_test_check_eq(test, lh_time_get_second(&t), 0);
    lh_test_check_eq(test, lh_time_parse("24:00:00", 8, &t), lh_bool_false);
}

lh_void
time_format_zero_pads(lh_test_t *test)
{
    const lh_time_t t = lh_time_initializer(9, 5, 0);
    lh_char_t buf[LH_TIME_TEXT_MAX];
    const lh_usize_t n = lh_time_format(&t, buf, sizeof(buf));
    lh_test_check_eq(test, n, 8U);
    lh_test_check_chars_eq(test, buf, n, "09:05:00");
}

lh_void
time_compare_less_greater(lh_test_t *test)
{
    const lh_time_t earlier = lh_time_initializer(9, 5, 0);
    const lh_time_t later = lh_time_initializer(9, 5, 1);

    lh_test_check_eq(test, lh_time_is_less(&earlier, &later), lh_bool_true);
    lh_test_check_eq(test, lh_time_is_greater(&later, &earlier), lh_bool_true);
    lh_test_check_eq(test, lh_time_is_less(&earlier, &earlier), lh_bool_false);
    lh_test_check_eq(test, lh_time_is_at_least(&later, &earlier), lh_bool_true);
}

lh_void
time_add_wraps_into_days(lh_test_t *test)
{
    lh_time_t time = lh_time_initializer(23, 50, 40);
    const lh_time_t addend = lh_time_initializer(1, 20, 30);

    lh_test_check_eq(test, lh_time_add(&time, &addend), 1U);
    lh_test_check_eq(test, lh_time_get_hour(&time), 1);
    lh_test_check_eq(test, lh_time_get_minute(&time), 11);
    lh_test_check_eq(test, lh_time_get_second(&time), 10);
}

lh_void
time_sub_borrows_days(lh_test_t *test)
{
    lh_time_t time = lh_time_initializer(1, 11, 10);
    const lh_time_t subtrahend = lh_time_initializer(1, 20, 30);

    lh_test_check_eq(test, lh_time_sub(&time, &subtrahend), 1U);
    lh_test_check_eq(test, lh_time_get_hour(&time), 23);
    lh_test_check_eq(test, lh_time_get_minute(&time), 50);
    lh_test_check_eq(test, lh_time_get_second(&time), 40);
}

lh_void
time_add_hour_wraps_into_days(lh_test_t *test)
{
    lh_time_t time = lh_time_initializer(20, 0, 0);

    lh_test_check_eq(test, lh_time_add_hour(&time, 6), 1U);
    lh_test_check_eq(test, lh_time_get_hour(&time), 2);
}

lh_void
time_seconds_of_day_known_offset(lh_test_t *test)
{
    const lh_time_t t = lh_time_initializer(1, 1, 1);
    lh_test_check_eq(test, lh_time_seconds_of_day(&t), 3661U);
}

lh_void
time_from_seconds_of_day_roundtrip(lh_test_t *test)
{
    const lh_time_t t = lh_time_initializer(9, 5, 30);
    lh_time_t result;

    lh_time_from_seconds_of_day(lh_time_seconds_of_day(&t), &result);

    lh_test_check_eq(test, lh_time_equals(&t, &result), lh_bool_true);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(time_parse, padded),
    lh_test_entry_of(time_format, zero_pads),
    lh_test_entry_of(time_compare, less_greater),
    lh_test_entry_of(time_add, wraps_into_days),
    lh_test_entry_of(time_sub, borrows_days),
    lh_test_entry_of(time_add_hour, wraps_into_days),
    lh_test_entry_of(time_seconds_of_day, known_offset),
    lh_test_entry_of(time_from_seconds_of_day, roundtrip),
};

const lh_test_list_t lh_core_time_tests = lh_test_list_initializer(entries);
