#include <lh/core/time/second.h>
#include <lh/core/time/second/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
time_second_init_pointer_and_brace(lh_test_t *test)
{
    lh_time_second_t via_macro = lh_time_second_initializer(10);
    lh_time_second_t via_fn;

    lh_time_second_init(&via_fn, 10);
    lh_test_check_eq(test, lh_time_second_get(&via_macro), 10);
    lh_test_check_eq(test, lh_time_second_equals(&via_macro, &via_fn), lh_bool_true);
}

lh_void
time_second_set_wraps_and_returns_minutes(lh_test_t *test)
{
    lh_time_second_t second = lh_time_second_initializer(0);
    lh_test_check_eq(test, lh_time_second_set(&second, 125), 2U);
    lh_test_check_eq(test, lh_time_second_get(&second), 5);
}

lh_void
time_second_set_in_range_is_zero_overflow(lh_test_t *test)
{
    lh_time_second_t second = lh_time_second_initializer(0);
    lh_test_check_eq(test, lh_time_second_set(&second, 59), 0U);
    lh_test_check_eq(test, lh_time_second_get(&second), 59);
}

lh_void
time_second_add_carries_into_minutes(lh_test_t *test)
{
    lh_time_second_t second = lh_time_second_initializer(50);
    lh_test_check_eq(test, lh_time_second_add(&second, 20), 1U);
    lh_test_check_eq(test, lh_time_second_get(&second), 10);
}

lh_void
time_second_compare_equals_and_is_at_least(lh_test_t *test)
{
    const lh_time_second_t a = lh_time_second_initializer(10);
    const lh_time_second_t b = lh_time_second_initializer(10);
    const lh_time_second_t c = lh_time_second_initializer(11);

    lh_test_check_eq(test, lh_time_second_equals(&a, &b), lh_bool_true);
    lh_test_check_eq(test, lh_time_second_equals(&a, &c), lh_bool_false);
    lh_test_check_eq(test, lh_time_second_is_at_least(&c, &a), lh_bool_true);
    lh_test_check_eq(test, lh_time_second_is_at_least(&a, &c), lh_bool_false);
    lh_test_check_eq(test, lh_time_second_is_at_least(&a, &b), lh_bool_true);
    lh_test_check_eq(test, lh_time_second_is_less(&a, &c), lh_bool_true);
    lh_test_check_eq(test, lh_time_second_is_less(&a, &b), lh_bool_false);
    lh_test_check_eq(test, lh_time_second_is_greater(&c, &a), lh_bool_true);
    lh_test_check_eq(test, lh_time_second_is_greater(&a, &c), lh_bool_false);
}

lh_void
time_second_sub_borrows_minutes(lh_test_t *test)
{
    lh_time_second_t second = lh_time_second_initializer(10);
    lh_test_check_eq(test, lh_time_second_sub(&second, 20), 1U);
    lh_test_check_eq(test, lh_time_second_get(&second), 50);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(time_second_init, pointer_and_brace),
    lh_test_entry_of(time_second_set, wraps_and_returns_minutes),
    lh_test_entry_of(time_second_set, in_range_is_zero_overflow),
    lh_test_entry_of(time_second_add, carries_into_minutes),
    lh_test_entry_of(time_second_compare, equals_and_is_at_least),
    lh_test_entry_of(time_second_sub, borrows_minutes),
};

const lh_test_list_t lh_core_time_second_tests = lh_test_list_initializer(entries);
