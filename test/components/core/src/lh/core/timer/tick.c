#include <lh/core/timer/tick.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
tick_compare_suite(lh_test_t *test)
{
    lh_test_check_eq(test, lh_tick_equals(10, 10), lh_bool_true);
    lh_test_check_eq(test, lh_tick_equals(10, 11), lh_bool_false);
    lh_test_check_eq(test, lh_tick_is_at_least(10, 10), lh_bool_true);
    lh_test_check_eq(test, lh_tick_is_at_least(11, 10), lh_bool_true);
    lh_test_check_eq(test, lh_tick_is_at_least(9, 10), lh_bool_false);
    lh_test_check_eq(test, lh_tick_is_less(9, 10), lh_bool_true);
    lh_test_check_eq(test, lh_tick_is_less(10, 10), lh_bool_false);
    lh_test_check_eq(test, lh_tick_is_greater(11, 10), lh_bool_true);
    lh_test_check_eq(test, lh_tick_is_greater(10, 11), lh_bool_false);
}

lh_void
tick_elapsed_counts_across_the_wrap(lh_test_t *test)
{
    lh_test_check_eq(test, lh_tick_elapsed(0xFFFFFFF0U, 0x10U), 0x20U);
    lh_test_check_eq(test, lh_tick_elapsed(100U, 150U), 50U);
    lh_test_check_eq(test, lh_tick_elapsed(7U, 7U), 0U);
    lh_test_check_eq(test, lh_tick_elapsed(0U, 0xFFFFFFFFU), 0xFFFFFFFFU);
}

lh_void
tick_is_after_reads_the_distance_as_signed(lh_test_t *test)
{
    lh_test_check_eq(test, lh_tick_is_after(0x10U, 0xFFFFFFF0U), lh_bool_true);
    lh_test_check_eq(test, lh_tick_is_after(0xFFFFFFF0U, 0x10U), lh_bool_false);
    lh_test_check_eq(test, lh_tick_is_after(11U, 10U), lh_bool_true);
    lh_test_check_eq(test, lh_tick_is_after(10U, 11U), lh_bool_false);
    lh_test_check_eq(test, lh_tick_is_after(5U, 5U), lh_bool_false);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(tick_compare, suite),
    lh_test_entry_of(tick_elapsed, counts_across_the_wrap),
    lh_test_entry_of(tick_is_after, reads_the_distance_as_signed),
};

const lh_test_list_t lh_core_timer_tick_tests = lh_test_list_initializer(entries);
