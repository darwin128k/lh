#include <lh/core/time/hour.h>
#include <lh/core/time/hour/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
time_hour_init_pointer_and_brace(lh_test_t *test)
{
    lh_time_hour_t via_macro = lh_time_hour_initializer(9);
    lh_time_hour_t via_fn;

    lh_time_hour_init(&via_fn, 9);
    lh_test_check_eq(test, lh_time_hour_get(&via_macro), 9);
    lh_test_check_eq(test, lh_time_hour_equals(&via_macro, &via_fn), lh_bool_true);
}

lh_void
time_hour_set_wraps_and_returns_days(lh_test_t *test)
{
    lh_time_hour_t hour = lh_time_hour_initializer(0);
    lh_test_check_eq(test, lh_time_hour_set(&hour, 50), 2U);
    lh_test_check_eq(test, lh_time_hour_get(&hour), 2);
}

lh_void
time_hour_add_carries_into_days(lh_test_t *test)
{
    lh_time_hour_t hour = lh_time_hour_initializer(20);
    lh_test_check_eq(test, lh_time_hour_add(&hour, 6), 1U);
    lh_test_check_eq(test, lh_time_hour_get(&hour), 2);
}

lh_void
time_hour_sub_borrows_days(lh_test_t *test)
{
    lh_time_hour_t hour = lh_time_hour_initializer(2);
    lh_test_check_eq(test, lh_time_hour_sub(&hour, 6), 1U);
    lh_test_check_eq(test, lh_time_hour_get(&hour), 20);
}

lh_void
time_hour_compare_equals_and_is_at_least(lh_test_t *test)
{
    const lh_time_hour_t a = lh_time_hour_initializer(9);
    const lh_time_hour_t b = lh_time_hour_initializer(9);
    const lh_time_hour_t c = lh_time_hour_initializer(10);

    lh_test_check_eq(test, lh_time_hour_equals(&a, &b), lh_bool_true);
    lh_test_check_eq(test, lh_time_hour_is_at_least(&c, &a), lh_bool_true);
    lh_test_check_eq(test, lh_time_hour_is_at_least(&a, &c), lh_bool_false);
    lh_test_check_eq(test, lh_time_hour_is_less(&a, &c), lh_bool_true);
    lh_test_check_eq(test, lh_time_hour_is_greater(&c, &a), lh_bool_true);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(time_hour_init, pointer_and_brace),
    lh_test_entry_of(time_hour_set, wraps_and_returns_days),
    lh_test_entry_of(time_hour_add, carries_into_days),
    lh_test_entry_of(time_hour_sub, borrows_days),
    lh_test_entry_of(time_hour_compare, equals_and_is_at_least),
};

const lh_test_list_t lh_core_time_hour_tests = lh_test_list_initializer(entries);
