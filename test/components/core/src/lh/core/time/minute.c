#include <lh/core/time/minute.h>
#include <lh/core/time/minute/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
time_minute_init_pointer_and_brace(lh_test_t *test)
{
    lh_time_minute_t via_macro = lh_time_minute_initializer(10);
    lh_time_minute_t via_fn;

    lh_time_minute_init(&via_fn, 10);
    lh_test_check_eq(test, lh_time_minute_get(&via_macro), 10);
    lh_test_check_eq(test, lh_time_minute_equals(&via_macro, &via_fn), lh_bool_true);
}

lh_void
time_minute_set_wraps_and_returns_hours(lh_test_t *test)
{
    lh_time_minute_t minute = lh_time_minute_initializer(0);
    lh_test_check_eq(test, lh_time_minute_set(&minute, 125), 2U);
    lh_test_check_eq(test, lh_time_minute_get(&minute), 5);
}

lh_void
time_minute_add_carries_into_hours(lh_test_t *test)
{
    lh_time_minute_t minute = lh_time_minute_initializer(50);
    lh_test_check_eq(test, lh_time_minute_add(&minute, 20), 1U);
    lh_test_check_eq(test, lh_time_minute_get(&minute), 10);
}

lh_void
time_minute_sub_borrows_hours(lh_test_t *test)
{
    lh_time_minute_t minute = lh_time_minute_initializer(10);
    lh_test_check_eq(test, lh_time_minute_sub(&minute, 20), 1U);
    lh_test_check_eq(test, lh_time_minute_get(&minute), 50);
}

lh_void
time_minute_compare_equals_and_is_at_least(lh_test_t *test)
{
    const lh_time_minute_t a = lh_time_minute_initializer(10);
    const lh_time_minute_t b = lh_time_minute_initializer(10);
    const lh_time_minute_t c = lh_time_minute_initializer(11);

    lh_test_check_eq(test, lh_time_minute_equals(&a, &b), lh_bool_true);
    lh_test_check_eq(test, lh_time_minute_is_at_least(&c, &a), lh_bool_true);
    lh_test_check_eq(test, lh_time_minute_is_at_least(&a, &c), lh_bool_false);
    lh_test_check_eq(test, lh_time_minute_is_less(&a, &c), lh_bool_true);
    lh_test_check_eq(test, lh_time_minute_is_greater(&c, &a), lh_bool_true);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(time_minute_init, pointer_and_brace),
    lh_test_entry_of(time_minute_set, wraps_and_returns_hours),
    lh_test_entry_of(time_minute_add, carries_into_hours),
    lh_test_entry_of(time_minute_sub, borrows_hours),
    lh_test_entry_of(time_minute_compare, equals_and_is_at_least),
};

const lh_test_list_t lh_core_time_minute_tests = lh_test_list_initializer(entries);
