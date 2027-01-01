#include <lh/core/date/initializer.h>
#include <lh/core/datetime/initializer.h>
#include <lh/core/time/initializer.h>
#include <lh/core/timestamp.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
timestamp_from_datetime_known_epoch_offset(lh_test_t *test)
{
    const lh_datetime_t dt =
        lh_datetime_initializer(lh_date_initializer(1970, 1, 2), lh_time_initializer(0, 0, 1));

    lh_test_check_eq(test, lh_timestamp_from_datetime(&dt), 86401);
}

lh_void
timestamp_to_datetime_roundtrip(lh_test_t *test)
{
    const lh_datetime_t dt =
        lh_datetime_initializer(lh_date_initializer(2026, 9, 16), lh_time_initializer(9, 5, 30));
    lh_datetime_t out = {0};

    lh_timestamp_to_datetime(lh_timestamp_from_datetime(&dt), &out);
    lh_test_check_eq(test, lh_datetime_equals(&dt, &out), lh_bool_true);
}

lh_void
timestamp_to_datetime_before_epoch(lh_test_t *test)
{
    const lh_datetime_t dt =
        lh_datetime_initializer(lh_date_initializer(1969, 12, 31), lh_time_initializer(23, 0, 0));
    lh_datetime_t out = {0};

    const lh_timestamp_t ts = lh_timestamp_from_datetime(&dt);
    lh_test_check_eq(test, ts, -3600);

    lh_timestamp_to_datetime(ts, &out);
    lh_test_check_eq(test, lh_datetime_equals(&dt, &out), lh_bool_true);
}

lh_void
timestamp_from_date_midnight(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(1970, 1, 1);
    lh_test_check_eq(test, lh_timestamp_from_date(&date), 0);
}

lh_void
timestamp_from_time_seconds_since_midnight(lh_test_t *test)
{
    const lh_time_t time = lh_time_initializer(1, 1, 1);
    lh_test_check_eq(test, lh_timestamp_from_time(&time), 3661);
}

lh_void
timestamp_get_components_matches_source_fields(lh_test_t *test)
{
    const lh_datetime_t dt =
        lh_datetime_initializer(lh_date_initializer(2026, 9, 16), lh_time_initializer(9, 5, 30));
    const lh_timestamp_t ts = lh_timestamp_from_datetime(&dt);

    lh_test_check_eq(test, lh_timestamp_get_year(ts), 2026);
    lh_test_check_eq(test, lh_timestamp_get_month(ts), 9);
    lh_test_check_eq(test, lh_timestamp_get_day(ts), 16);
    lh_test_check_eq(test, lh_timestamp_get_hour(ts), 9);
    lh_test_check_eq(test, lh_timestamp_get_minute(ts), 5);
    lh_test_check_eq(test, lh_timestamp_get_second(ts), 30);
}

lh_void
timestamp_add_seconds_wraps_into_next_day(lh_test_t *test)
{
    const lh_datetime_t dt =
        lh_datetime_initializer(lh_date_initializer(2026, 9, 16), lh_time_initializer(23, 59, 0));
    const lh_timestamp_t shifted = lh_timestamp_add_seconds(lh_timestamp_from_datetime(&dt), 120);

    lh_test_check_eq(test, lh_timestamp_get_day(shifted), 17);
    lh_test_check_eq(test, lh_timestamp_get_hour(shifted), 0);
    lh_test_check_eq(test, lh_timestamp_get_minute(shifted), 1);
}

lh_void
timestamp_sub_seconds_borrows_from_previous_day(lh_test_t *test)
{
    const lh_datetime_t dt =
        lh_datetime_initializer(lh_date_initializer(2026, 9, 16), lh_time_initializer(0, 0, 30));
    const lh_timestamp_t shifted = lh_timestamp_sub_seconds(lh_timestamp_from_datetime(&dt), 60);

    lh_test_check_eq(test, lh_timestamp_get_day(shifted), 15);
    lh_test_check_eq(test, lh_timestamp_get_hour(shifted), 23);
    lh_test_check_eq(test, lh_timestamp_get_minute(shifted), 59);
    lh_test_check_eq(test, lh_timestamp_get_second(shifted), 30);
}

lh_void
timestamp_add_days_crosses_month_boundary(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(2026, 1, 31);
    const lh_timestamp_t shifted = lh_timestamp_add_days(lh_timestamp_from_date(&date), 1);

    lh_test_check_eq(test, lh_timestamp_get_month(shifted), 2);
    lh_test_check_eq(test, lh_timestamp_get_day(shifted), 1);
}

lh_void
timestamp_sub_days_crosses_month_boundary(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(2026, 3, 1);
    const lh_timestamp_t shifted = lh_timestamp_sub_days(lh_timestamp_from_date(&date), 1);

    lh_test_check_eq(test, lh_timestamp_get_month(shifted), 2);
    lh_test_check_eq(test, lh_timestamp_get_day(shifted), 28);
}

lh_void
timestamp_add_months_clamps_day_on_shorter_month(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(2026, 1, 31);
    const lh_timestamp_t shifted = lh_timestamp_add_months(lh_timestamp_from_date(&date), 1);

    lh_test_check_eq(test, lh_timestamp_get_year(shifted), 2026);
    lh_test_check_eq(test, lh_timestamp_get_month(shifted), 2);
    lh_test_check_eq(test, lh_timestamp_get_day(shifted), 28);
}

lh_void
timestamp_add_months_carries_into_next_year(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(2026, 12, 15);
    const lh_timestamp_t shifted = lh_timestamp_add_months(lh_timestamp_from_date(&date), 2);

    lh_test_check_eq(test, lh_timestamp_get_year(shifted), 2027);
    lh_test_check_eq(test, lh_timestamp_get_month(shifted), 2);
    lh_test_check_eq(test, lh_timestamp_get_day(shifted), 15);
}

lh_void
timestamp_sub_months_borrows_from_previous_year(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(2027, 1, 15);
    const lh_timestamp_t shifted = lh_timestamp_sub_months(lh_timestamp_from_date(&date), 2);

    lh_test_check_eq(test, lh_timestamp_get_year(shifted), 2026);
    lh_test_check_eq(test, lh_timestamp_get_month(shifted), 11);
    lh_test_check_eq(test, lh_timestamp_get_day(shifted), 15);
}

lh_void
timestamp_add_years_leap_day_clamps_on_non_leap_target(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(2024, 2, 29);
    const lh_timestamp_t shifted = lh_timestamp_add_years(lh_timestamp_from_date(&date), 1);

    lh_test_check_eq(test, lh_timestamp_get_year(shifted), 2025);
    lh_test_check_eq(test, lh_timestamp_get_month(shifted), 2);
    lh_test_check_eq(test, lh_timestamp_get_day(shifted), 28);
}

lh_void
timestamp_sub_years_plain_year_step_back(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(2026, 9, 16);
    const lh_timestamp_t shifted = lh_timestamp_sub_years(lh_timestamp_from_date(&date), 3);

    lh_test_check_eq(test, lh_timestamp_get_year(shifted), 2023);
    lh_test_check_eq(test, lh_timestamp_get_month(shifted), 9);
    lh_test_check_eq(test, lh_timestamp_get_day(shifted), 16);
}

lh_void
timestamp_diff_seconds_between_two_points(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(2026, 9, 16);
    const lh_timestamp_t self = lh_timestamp_from_date(&date);
    const lh_timestamp_t other = lh_timestamp_sub_days(self, 1);

    lh_test_check_eq(test, lh_timestamp_diff(self, other), 86400);
    lh_test_check_eq(test, lh_timestamp_diff(other, self), -86400);
}

lh_void
timestamp_compare_equals_and_ordering(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(2026, 9, 16);
    const lh_timestamp_t self = lh_timestamp_from_date(&date);
    const lh_timestamp_t later = lh_timestamp_add_seconds(self, 1);

    lh_test_check_eq(test, lh_timestamp_equals(self, self), lh_bool_true);
    lh_test_check_eq(test, lh_timestamp_equals(self, later), lh_bool_false);
    lh_test_check_eq(test, lh_timestamp_is_at_least(later, self), lh_bool_true);
    lh_test_check_eq(test, lh_timestamp_is_less(self, later), lh_bool_true);
    lh_test_check_eq(test, lh_timestamp_is_greater(later, self), lh_bool_true);
    lh_test_check_eq(test, lh_timestamp_is_less(self, self), lh_bool_false);
}

lh_void
timestamp_floor_div_rounds_toward_negative_infinity(lh_test_t *test)
{
    lh_test_check_eq(test, lh_timestamp_floor_div(7, 2), 3);
    lh_test_check_eq(test, lh_timestamp_floor_div(-7, 2), -4);
    lh_test_check_eq(test, lh_timestamp_floor_div(-6, 2), -3);
    lh_test_check_eq(test, lh_timestamp_floor_div(6, 2), 3);
}

lh_void
timestamp_floor_mod_always_has_sign_of_divisor(lh_test_t *test)
{
    lh_test_check_eq(test, lh_timestamp_floor_mod(7, 2), 1);
    lh_test_check_eq(test, lh_timestamp_floor_mod(-7, 2), 1);
    lh_test_check_eq(test, lh_timestamp_floor_mod(-6, 2), 0);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(timestamp_from_datetime, known_epoch_offset),
    lh_test_entry_of(timestamp_to_datetime, roundtrip),
    lh_test_entry_of(timestamp_to_datetime, before_epoch),
    lh_test_entry_of(timestamp_from_date, midnight),
    lh_test_entry_of(timestamp_from_time, seconds_since_midnight),
    lh_test_entry_of(timestamp_get_components, matches_source_fields),
    lh_test_entry_of(timestamp_add_seconds, wraps_into_next_day),
    lh_test_entry_of(timestamp_sub_seconds, borrows_from_previous_day),
    lh_test_entry_of(timestamp_add_days, crosses_month_boundary),
    lh_test_entry_of(timestamp_sub_days, crosses_month_boundary),
    lh_test_entry_of(timestamp_add_months, clamps_day_on_shorter_month),
    lh_test_entry_of(timestamp_add_months, carries_into_next_year),
    lh_test_entry_of(timestamp_sub_months, borrows_from_previous_year),
    lh_test_entry_of(timestamp_add_years, leap_day_clamps_on_non_leap_target),
    lh_test_entry_of(timestamp_sub_years, plain_year_step_back),
    lh_test_entry_of(timestamp_diff, seconds_between_two_points),
    lh_test_entry_of(timestamp_compare, equals_and_ordering),
    lh_test_entry_of(timestamp_floor_div, rounds_toward_negative_infinity),
    lh_test_entry_of(timestamp_floor_mod, always_has_sign_of_divisor),
};

const lh_test_list_t lh_core_timestamp_tests = lh_test_list_initializer(entries);
