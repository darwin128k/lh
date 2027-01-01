#include <lh/rail/base/initializer.h>
#include <lh/rail/runtime/base.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
rail_runtime_base_both_reads_name_the_one_slot(lh_test_t *test)
{
    lh_test_check_eq(test, lh_rail_runtime_base_get(), lh_rail_runtime_base_get_mut());
}

lh_void
rail_runtime_base_the_host_fills_and_empties_it(lh_test_t *test)
{
    lh_rail_base_t saved = lh_rail_base_empty_initializer();
    lh_rail_base_assign(&saved, lh_rail_runtime_base_get());

    const lh_rail_base_t empty = lh_rail_base_empty_initializer();
    lh_rail_base_assign(lh_rail_runtime_base_get_mut(), &empty);
    lh_test_check(test, !lh_rail_base_has_clock(lh_rail_runtime_base_get()));
    lh_test_check(test, !lh_rail_base_has_thread(lh_rail_runtime_base_get()));

    lh_rail_base_assign(lh_rail_runtime_base_get_mut(), &saved);
    lh_test_check_eq(test, lh_rail_base_get_now_cb(lh_rail_runtime_base_get()),
                     lh_rail_base_get_now_cb(&saved));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(rail_runtime_base, both_reads_name_the_one_slot),
    lh_test_entry_of(rail_runtime_base, the_host_fills_and_empties_it),
};

const lh_test_list_t lh_rail_runtime_base_tests = lh_test_list_initializer(entries);
