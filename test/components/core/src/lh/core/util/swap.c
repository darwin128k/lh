#include <lh/core/util/swap.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
util_swap_exchanges_two_values(lh_test_t *test)
{
    int a = 10;
    int b = 20;
    lh_swap(int, a, b);
    lh_test_check_eq(test, a, 20);
    lh_test_check_eq(test, b, 10);
}

lh_void
util_swap_swap_no_temp_exchanges_two_values(lh_test_t *test)
{
    unsigned a = 1U;
    unsigned b = 2U;
    lh_swap_no_temp(a, b);
    lh_test_check_eq(test, a, 2U);
    lh_test_check_eq(test, b, 1U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(util_swap, exchanges_two_values),
    lh_test_entry_of(util_swap, swap_no_temp_exchanges_two_values),
};

const lh_test_list_t lh_core_util_swap_tests = lh_test_list_initializer(entries);
