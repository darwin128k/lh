/**
 * @file filter.c
 * @brief Full names and patterns.
 */

#include <lh/test/check.h>
#include <lh/test/filter.h>
#include <lh/test/list.h>

lh_bool_t
test_filter_matches(lh_str_cptr pattern)
{
    const lh_test_entry_t entry = lh_test_entry_initializer("date", "leap_year", lh_null);

    return lh_test_filter_matches(pattern, &entry);
}

lh_void
test_filter_no_pattern_and_a_star_choose_everything(lh_test_t *test)
{
    lh_test_check(test, test_filter_matches(lh_null));
    lh_test_check(test, test_filter_matches("*"));
    lh_test_check(test, test_filter_matches("**"));
}

lh_void
test_filter_a_name_has_to_be_whole(lh_test_t *test)
{
    lh_test_check(test, test_filter_matches("date.leap_year"));
    lh_test_check(test, !test_filter_matches("date.leap"));
    lh_test_check(test, !test_filter_matches("date.leap_years"));
    lh_test_check(test, !test_filter_matches("leap_year"));
    lh_test_check(test, !test_filter_matches(""));
}

lh_void
test_filter_a_star_stands_for_any_characters(lh_test_t *test)
{
    lh_test_check(test, test_filter_matches("date.*"));
    lh_test_check(test, test_filter_matches("*.leap_year"));
    lh_test_check(test, test_filter_matches("date*year"));
    lh_test_check(test, test_filter_matches("*e*e*r"));
    lh_test_check(test, test_filter_matches("date.leap_year*"));
    lh_test_check(test, !test_filter_matches("time.*"));
    lh_test_check(test, !test_filter_matches("*month"));
}

lh_void
test_filter_a_star_tries_again_after_a_false_start(lh_test_t *test)
{
    /* The first "ea" is in "leap", the one that fits is in "year". */
    lh_test_check(test, test_filter_matches("*ear"));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_filter, no_pattern_and_a_star_choose_everything),
    lh_test_entry_of(test_filter, a_name_has_to_be_whole),
    lh_test_entry_of(test_filter, a_star_stands_for_any_characters),
    lh_test_entry_of(test_filter, a_star_tries_again_after_a_false_start),
};

const lh_test_list_t lh_test_filter_tests = lh_test_list_initializer(entries);
