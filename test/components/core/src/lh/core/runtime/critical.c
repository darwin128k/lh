#include <lh/core/critical/initializer.h>
#include <lh/core/runtime/critical.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

static int g_enters = 0;
static int g_leaves = 0;
static lh_usize_t g_state = 0u;

lh_usize_t
count_enter(lh_void)
{
    ++g_enters;
    return 7u;
}

lh_void
count_leave(lh_usize_t state)
{
    g_state = state;
    ++g_leaves;
}

lh_void
runtime_critical_both_reads_name_the_one_slot(lh_test_t *test)
{
    lh_test_check_eq(test, lh_runtime_critical_get(), lh_runtime_critical_get_mut());
}

lh_void
runtime_critical_enter_and_leave_go_through_the_slot(lh_test_t *test)
{
    lh_critical_t saved = lh_critical_empty_initializer();
    lh_critical_assign(&saved, lh_runtime_critical_get());

    const lh_critical_t counting = lh_critical_initializer(count_enter, count_leave);
    lh_critical_assign(lh_runtime_critical_get_mut(), &counting);
    g_enters = 0;
    g_leaves = 0;
    lh_runtime_critical_leave(lh_runtime_critical_enter());
    lh_test_check_eq(test, g_enters, 1);
    lh_test_check_eq(test, g_leaves, 1);
    lh_test_check_eq(test, g_state, 7u);

    lh_critical_assign(lh_runtime_critical_get_mut(), &saved);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(runtime_critical, both_reads_name_the_one_slot),
    lh_test_entry_of(runtime_critical, enter_and_leave_go_through_the_slot),
};

const lh_test_list_t lh_core_runtime_critical_tests = lh_test_list_initializer(entries);
