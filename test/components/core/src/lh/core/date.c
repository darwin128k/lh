#include <lh/core/char/map.h>
#include <lh/core/date.h>
#include <lh/core/date/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
date_parse_padded_and_leap(lh_test_t *test)
{
    lh_date_t date = {0};
    lh_test_require_eq(test, lh_date_parse("2026/09/16", 10, &date), lh_bool_true);
    lh_test_check_eq(test, lh_date_get_year(&date), 2026);
    lh_test_check_eq(test, lh_date_get_month(&date), 9);
    lh_test_check_eq(test, lh_date_get_day(&date), 16);

    lh_test_require_eq(test, lh_date_parse("2024/02/29", 10, &date), lh_bool_true);
    lh_test_check_eq(test, lh_date_parse("2023/02/29", 10, &date), lh_bool_false);
}

lh_void
date_format_zero_pads_month_day(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(2026, 9, 16);
    lh_char_t buf[LH_DATE_TEXT_MAX];
    const lh_usize_t n = lh_date_format(&date, buf, sizeof(buf));
    lh_test_check_eq(test, n, 10U);
    lh_test_check_chars_eq(test, buf, n, "2026/09/16");
}

lh_void
date_is_at_least_later_month(lh_test_t *test)
{
    const lh_date_t a = lh_date_initializer(2026, 10, 1);
    const lh_date_t b = lh_date_initializer(2026, 9, 30);
    lh_test_check_eq(test, lh_date_is_at_least(&a, &b), lh_bool_true);
    lh_test_check_eq(test, lh_date_equals(&a, &b), lh_bool_false);
}

lh_void
date_compare_less_greater(lh_test_t *test)
{
    const lh_date_t earlier = lh_date_initializer(2026, 9, 16);
    const lh_date_t later = lh_date_initializer(2026, 9, 17);

    lh_test_check_eq(test, lh_date_is_less(&earlier, &later), lh_bool_true);
    lh_test_check_eq(test, lh_date_is_greater(&later, &earlier), lh_bool_true);
    lh_test_check_eq(test, lh_date_is_less(&earlier, &earlier), lh_bool_false);
    lh_test_check_eq(test, lh_date_is_at_least(&later, &earlier), lh_bool_true);
}

lh_void
date_add_days_and_month_clamp(lh_test_t *test)
{
    lh_date_t date = lh_date_initializer(2026, 1, 31);
    const lh_date_t one_day = lh_date_initializer(0, 0, 1);
    const lh_date_t one_month = lh_date_initializer(0, 1, 0);

    lh_test_check_eq(test, lh_date_add(&date, &one_day), 0U);
    lh_test_check_eq(test, lh_date_get_month(&date), 2);
    lh_test_check_eq(test, lh_date_get_day(&date), 1);

    date = (lh_date_t)lh_date_initializer(2026, 1, 31);
    lh_test_check_eq(test, lh_date_add(&date, &one_month), 0U);
    lh_test_check_eq(test, lh_date_get_month(&date), 2);
    lh_test_check_eq(test, lh_date_get_day(&date), 28);
}

lh_void
date_sub_previous_month(lh_test_t *test)
{
    lh_date_t date = lh_date_initializer(2026, 3, 1);
    const lh_date_t one_day = lh_date_initializer(0, 0, 1);

    lh_test_check_eq(test, lh_date_sub(&date, &one_day), 0U);
    lh_test_check_eq(test, lh_date_get_month(&date), 2);
    lh_test_check_eq(test, lh_date_get_day(&date), 28);
}

lh_void
date_add_day_last_of_month(lh_test_t *test)
{
    lh_date_t date = lh_date_initializer(2026, 1, 31);

    lh_test_check_eq(test, lh_date_add_day(&date, 1), 0U);
    lh_test_check_eq(test, lh_date_get_month(&date), 2);
    lh_test_check_eq(test, lh_date_get_day(&date), 1);
}

lh_void
date_month_index_wrap_years(lh_test_t *test)
{
    lh_date_month_index_t index = LH_DATE_MONTH_INDEX_JANUARY;

    lh_test_check_eq(test, lh_date_month_index_add(&index, 13), 1U);
    lh_test_check_eq(test, index, LH_DATE_MONTH_INDEX_FEBRUARY);
}

lh_void
date_add_month_updates_date_in_place(lh_test_t *test)
{
    lh_date_t date = lh_date_initializer(2026, 1, 31);

    lh_test_check_eq(test, lh_date_add_month(&date, 1), 0U);
    lh_test_check_eq(test, lh_date_get_month(&date), 2);
    lh_test_check_eq(test, lh_date_get_day(&date), 28);
}

lh_void
date_sub_month_updates_date_in_place(lh_test_t *test)
{
    lh_date_t date = lh_date_initializer(2026, 3, 31);

    lh_test_check_eq(test, lh_date_sub_month(&date, 1), 0U);
    lh_test_check_eq(test, lh_date_get_month(&date), 2);
    lh_test_check_eq(test, lh_date_get_day(&date), 28);
}

lh_void
date_days_since_epoch_known_offsets(lh_test_t *test)
{
    const lh_date_t epoch = lh_date_initializer(1970, 1, 1);
    const lh_date_t after = lh_date_initializer(1970, 1, 2);
    const lh_date_t before = lh_date_initializer(1969, 12, 31);

    lh_test_check_eq(test, lh_date_days_since_epoch(&epoch), 0);
    lh_test_check_eq(test, lh_date_days_since_epoch(&after), 1);
    lh_test_check_eq(test, lh_date_days_since_epoch(&before), -1);
}

lh_void
date_from_epoch_days_roundtrip_before_and_after_epoch(lh_test_t *test)
{
    const lh_date_t date = lh_date_initializer(2026, 9, 16);
    lh_date_t result;

    lh_date_from_epoch_days(lh_date_days_since_epoch(&date), &result);
    lh_date_t before_epoch;

    lh_date_from_epoch_days(-1, &before_epoch);

    lh_test_check_eq(test, lh_date_equals(&date, &result), lh_bool_true);
    lh_test_check_eq(test, lh_date_get_year(&before_epoch), 1969);
    lh_test_check_eq(test, lh_date_get_month(&before_epoch), 12);
    lh_test_check_eq(test, lh_date_get_day(&before_epoch), 31);
}

/* lh_date_from_epoch_days finds the year in O(1) from the 400-year cycle. The
   reference here is the plain walk it replaced -- a year at a time, then a month at
   a time -- written out independently, and every day from 0000-01-01 to 9999-12-31
   has to come out the same and go back to the same day number. */
lh_void
date_from_epoch_days_matches_a_day_by_day_walk_for_ten_thousand_years(lh_test_t *test)
{
    const lh_s64_t first = -719528; /* 0000-01-01 */
    lh_s64_t days = first;
    lh_date_year_t year = 0;
    lh_date_month_t month = 1;
    lh_date_day_t day = 1;

    for (; year <= 9999; ++days)
    {
        lh_date_t got;

        lh_date_from_epoch_days(days, &got);

        lh_test_at(test, days);
        lh_test_require_eq(test, lh_date_get_year(&got), year);
        lh_test_at(test, days);
        lh_test_require_eq(test, lh_date_get_month(&got), month);
        lh_test_at(test, days);
        lh_test_require_eq(test, lh_date_get_day(&got), day);
        lh_test_require_eq(test, lh_date_days_since_epoch(&got), days);

        if (day < lh_date_days_in_month(year, month))
        {
            ++day;
            continue;
        }
        day = 1;
        if (month < 12)
        {
            ++month;
            continue;
        }
        month = 1;
        ++year;
    }
}

lh_void
date_year_from_days_from_zero_is_the_inverse_of_days_from_zero(lh_test_t *test)
{
    for (lh_s64_t y = -1000; y <= 70000; ++y)
    {
        const lh_s64_t start = lh_date_year_days_from_zero(y);

        lh_test_require_eq(test, lh_date_year_from_days_from_zero(start), y);
        lh_test_require_eq(test, lh_date_year_from_days_from_zero(start - 1), y - 1);
    }
}

lh_void
date_days_before_month_common_and_leap(lh_test_t *test)
{
    lh_test_check_eq(test, lh_date_days_before_month(2026, 1), 0);
    lh_test_check_eq(test, lh_date_days_before_month(2026, 3), 59);
    lh_test_check_eq(test, lh_date_days_before_month(2024, 3), 60);
    lh_test_check_eq(test, lh_date_days_before_month(2024, 12), 335);
    lh_test_check_eq(test, lh_date_days_before_month(2026, 13), 0);
}

lh_void
date_year_days_leap_and_common(lh_test_t *test)
{
    lh_test_check_eq(test, lh_date_year_days(2024), 366);
    lh_test_check_eq(test, lh_date_year_days(2026), 365);
    lh_test_check_eq(test, lh_date_year_days(2000), 366);
    lh_test_check_eq(test, lh_date_year_days(1900), 365);
}

lh_void
date_scalar_compare_year_month_day_index(lh_test_t *test)
{
    lh_test_check_eq(test, lh_date_year_equals(2026, 2026), lh_bool_true);
    lh_test_check_eq(test, lh_date_year_is_less(2025, 2026), lh_bool_true);
    lh_test_check_eq(test, lh_date_year_is_greater(2026, 2025), lh_bool_true);

    lh_test_check_eq(test, lh_date_month_equals(9, 9), lh_bool_true);
    lh_test_check_eq(test, lh_date_month_is_less(8, 9), lh_bool_true);
    lh_test_check_eq(test, lh_date_month_is_at_least(9, 9), lh_bool_true);

    lh_test_check_eq(test, lh_date_day_equals(16, 16), lh_bool_true);
    lh_test_check_eq(test, lh_date_day_is_less(15, 16), lh_bool_true);
    lh_test_check_eq(test, lh_date_day_is_greater(16, 15), lh_bool_true);

    lh_test_check_eq(test, lh_date_month_index_equals(0, 0), lh_bool_true);
    lh_test_check_eq(test, lh_date_month_index_is_less(0, 11), lh_bool_true);
    lh_test_check_eq(test, lh_date_month_index_is_greater(11, 0), lh_bool_true);
}

lh_void
date_ymd_is_valid_rejects_out_of_range_and_checks_calendar(lh_test_t *test)
{
    lh_test_check_eq(test, lh_date_ymd_is_valid(2024, 2, 29), lh_bool_true);
    lh_test_check_eq(test, lh_date_ymd_is_valid(2026, 2, 29), lh_bool_false);
    lh_test_check_eq(test, lh_date_ymd_is_valid(2026, 12, 31), lh_bool_true);

    lh_test_check_eq(test, lh_date_ymd_is_valid(2026, 13, 1), lh_bool_false);
    lh_test_check_eq(test, lh_date_ymd_is_valid(2026, 0, 1), lh_bool_false);
    lh_test_check_eq(test, lh_date_ymd_is_valid(2026, 1, 32), lh_bool_false);
    lh_test_check_eq(test, lh_date_ymd_is_valid(2026, 1, 0), lh_bool_false);

    /* Values that would be truncated/wrapped by the date field widths. */
    lh_test_check_eq(test, lh_date_ymd_is_valid(65535, 12, 31), lh_bool_true);
    lh_test_check_eq(test, lh_date_ymd_is_valid(65536, 1, 1), lh_bool_false);
    lh_test_check_eq(test, lh_date_ymd_is_valid(2026, 257, 1), lh_bool_false);
    lh_test_check_eq(test, lh_date_ymd_is_valid(2026, 1, 257), lh_bool_false);
}

lh_void
date_by_a_dash_date_round_trips_and_needs_its_separator(lh_test_t *test)
{
    lh_char_t text[LH_DATE_TEXT_MAX + 1] = {0};

    lh_date_t date;
    lh_test_require(test, lh_date_parse_by("2026-10-29", 10, lh_char_map_minus, &date));
    lh_test_check_eq(test, lh_date_get_year(&date), 2026);
    lh_test_check_eq(test, lh_date_get_month(&date), 10);
    lh_test_check_eq(test, lh_date_get_day(&date), 29);
    lh_test_check(test, !lh_date_parse_by("2026/10/29", 10, lh_char_map_minus, &date));
    lh_test_check(test, !lh_date_parse_by("2026-02-30", 10, lh_char_map_minus, &date));
    lh_test_require_eq(test, lh_date_format_by(&date, text, sizeof(text), lh_char_map_minus), 10U);
    lh_test_check_text_eq(test, text, "2026-10-29");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(date_parse, padded_and_leap),
    lh_test_entry_of(date_format, zero_pads_month_day),
    lh_test_entry_of(date_is_at_least, later_month),
    lh_test_entry_of(date_compare, less_greater),
    lh_test_entry_of(date_add, days_and_month_clamp),
    lh_test_entry_of(date_sub, previous_month),
    lh_test_entry_of(date_add_day, last_of_month),
    lh_test_entry_of(date_month_index, wrap_years),
    lh_test_entry_of(date_add_month, updates_date_in_place),
    lh_test_entry_of(date_sub_month, updates_date_in_place),
    lh_test_entry_of(date_days_since_epoch, known_offsets),
    lh_test_entry_of(date_from_epoch_days, roundtrip_before_and_after_epoch),
    lh_test_entry_of(date_from_epoch_days, matches_a_day_by_day_walk_for_ten_thousand_years),
    lh_test_entry_of(date_year_from_days_from_zero, is_the_inverse_of_days_from_zero),
    lh_test_entry_of(date_days_before_month, common_and_leap),
    lh_test_entry_of(date_year_days, leap_and_common),
    lh_test_entry_of(date_scalar_compare, year_month_day_index),
    lh_test_entry_of(date_ymd_is_valid, rejects_out_of_range_and_checks_calendar),
    lh_test_entry_of(date_by, a_dash_date_round_trips_and_needs_its_separator),
};

const lh_test_list_t lh_core_date_tests = lh_test_list_initializer(entries);
