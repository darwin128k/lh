#include <lh/core/util/memory.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
util_memory_size_rest_in_range_subtracts(lh_test_t *test)
{
    lh_test_check_eq(test, lh_memory_size_rest(10u, 3u), 7u);
    lh_test_check_eq(test, lh_memory_size_rest(10u, 0u), 10u);
    lh_test_check_eq(test, lh_memory_size_rest(10u, 10u), 0u);
}

lh_void
util_memory_size_rest_past_end_is_zero(lh_test_t *test)
{
    lh_test_check_eq(test, lh_memory_size_rest(3u, 10u), 0u);
}

lh_void
util_memory_scan_bound_remaining_address_space(lh_test_t *test)
{
    char x = 0;
    lh_test_check_eq(test, lh_memory_scan_bound(&x),
                     lh_addr_diff(LH_USIZE_T_MAX, lh_ptr_to_uaddr(&x)));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(util_memory_size_rest, in_range_subtracts),
    lh_test_entry_of(util_memory_size_rest, past_end_is_zero),
    lh_test_entry_of(util_memory_scan_bound, remaining_address_space),
};

const lh_test_list_t lh_core_util_memory_tests = lh_test_list_initializer(entries);
