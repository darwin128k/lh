/**
 * @file set.c
 * @brief Reference counting without duplicate ownership state.
 */

#include <lh/core/ref/set.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
ref_set_count_multiple_objects(lh_test_t *test)
{
    lh_ref_set_t set;
    lh_ref_set_init(&set);
    lh_uint_t a = 1U;
    lh_uint_t b = 2U;
    lh_ref_set_ref_t first = {0};
    lh_ref_set_ref_t second = {0};
    lh_ref_set_ref_t third = {0};
    lh_test_check_eq(test, lh_ref_set_get_count(&set, lh_null), 0U);
    lh_test_require(test, lh_ref_set_try_acquire(&set, &a, &first));
    lh_test_require(test, lh_ref_set_try_acquire(&set, &a, &second));
    lh_test_require(test, lh_ref_set_try_acquire(&set, &b, &third));
    lh_test_check_eq(test, lh_ref_set_get_count(&set, &a), 2U);
    lh_test_check_eq(test, lh_ref_set_get_count(&set, &b), 1U);
    lh_test_check_eq(test, lh_ref_set_get_count(&set, lh_null), 3U);
    lh_test_check(test, lh_ref_set_ref_get_target(&first) == &a);
    lh_test_require(test, lh_ref_set_ref_try_release(&second));
    lh_test_check_eq(test, lh_ref_set_get_count(&set, &a), 1U);
    lh_test_require(test, lh_ref_set_ref_try_release(&first));
    lh_test_check(test, !lh_ref_set_has_refs(&set, &a));
    lh_test_check(test, lh_ref_set_has_refs(&set, lh_null));
    lh_test_require(test, lh_ref_set_ref_try_release(&third));
    lh_test_check(test, !lh_ref_set_has_refs(&set, lh_null));
    lh_test_check(test, lh_ref_set_ref_try_release(&third));
}

lh_void
ref_set_copy_and_cross_owner(lh_test_t *test)
{
    lh_ref_set_t first;
    lh_ref_set_t second;
    lh_ref_set_init(&first);
    lh_ref_set_init(&second);
    lh_uint_t target = 7U;
    lh_ref_set_ref_t ref = {0};
    lh_test_require(test, lh_ref_set_try_acquire(&first, &target, &ref));
    lh_ref_set_ref_t copy = ref;
    lh_ref_set_t copied_set = first;
    lh_test_check(test, !lh_ref_set_is_valid(&copied_set));
    lh_test_check(test, !lh_ref_set_try_acquire(&second, &target, &ref));
    lh_test_check(test, !lh_ref_set_try_acquire(&first, &target, &copy));
    lh_test_check(test, !lh_ref_set_ref_is_live(&copy));
    lh_test_check(test, lh_ref_set_ref_get_target(&copy) == lh_null);
    lh_test_check(test, !lh_ref_set_ref_try_release(&copy));
    lh_test_check_eq(test, lh_ref_set_get_count(&first, &target), 1U);
    lh_test_check_eq(test, lh_ref_set_get_count(&second, &target), 0U);
    lh_test_require(test, lh_ref_set_ref_try_release(&ref));
    lh_test_require(test, lh_ref_set_try_acquire(&second, &target, &ref));
    lh_test_check(test, !lh_ref_set_ref_try_release(&copy));
    lh_test_check_eq(test, lh_ref_set_get_count(&second, &target), 1U);
    lh_test_require(test, lh_ref_set_ref_try_release(&ref));
}

lh_void
ref_set_invalid_and_checked_forms(lh_test_t *test)
{
    lh_ref_set_t set = {0};
    lh_ref_set_ref_t ref = {0};
    lh_uint_t target = 1U;
    lh_test_check(test, !lh_ref_set_try_acquire(&set, &target, &ref));
    lh_ref_set_init(&set);
    lh_test_check(test, !lh_ref_set_try_acquire(&set, lh_null, &ref));
    lh_test_check(test, !lh_ref_set_try_acquire(&set, &target, lh_null));
    lh_test_check(test, !lh_ref_set_ref_try_release(lh_null));
    lh_test_check(test, !lh_ref_set_ref_is_live(&ref));
    lh_ref_set_acquire(&set, &target, &ref);
    lh_test_check_death(test, lh_ref_set_acquire(&set, &target, &ref));
    lh_test_check_death(test, lh_ref_set_ref_release(lh_null));
    lh_ref_set_ref_release(&ref);
    lh_test_check(test, !lh_ref_set_has_refs(&set, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ref_set, count_multiple_objects),
    lh_test_entry_of(ref_set, copy_and_cross_owner),
    lh_test_entry_of(ref_set, invalid_and_checked_forms),
};

const lh_test_list_t lh_core_ref_set_tests = lh_test_list_initializer(entries);
