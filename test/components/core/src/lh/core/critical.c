#include <lh/core/critical.h>
#include <lh/core/critical/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

/* A fake section: counts how deep it is and hands out the depth as the token,
   as a Cortex-M one hands out the PRIMASK it found. */
static int g_depth = 0;
static int g_enters = 0;
static lh_usize_t g_last_leave = 99u;

lh_usize_t
fake_enter(lh_void)
{
    ++g_enters;
    return (lh_usize_t)(g_depth++);
}

lh_void
fake_leave(lh_usize_t state)
{
    --g_depth;
    g_last_leave = state;
}

lh_void
critical_empty_initializer_is_empty_and_does_nothing(lh_test_t *test)
{
    const lh_critical_t critical = lh_critical_empty_initializer();
    lh_test_check(test, lh_critical_is_empty(&critical));
    lh_test_check_eq(test, lh_critical_enter(&critical), 0u);
    lh_critical_leave(&critical, 5u);
}

lh_void
critical_initializer_holds_both_calls(lh_test_t *test)
{
    const lh_critical_t critical = lh_critical_initializer(fake_enter, fake_leave);
    lh_test_check_eq(test, lh_critical_get_enter_cb(&critical), fake_enter);
    lh_test_check_eq(test, lh_critical_get_leave_cb(&critical), fake_leave);
    lh_test_check(test, !lh_critical_is_empty(&critical));
}

lh_void
critical_set_one_missing_call_makes_it_empty(lh_test_t *test)
{
    lh_critical_t critical = lh_critical_initializer(fake_enter, fake_leave);
    lh_critical_set_leave_cb(&critical, lh_null);
    lh_test_check(test, lh_critical_is_empty(&critical));
    g_enters = 0;
    lh_test_check_eq(test, lh_critical_enter(&critical), 0u);
    lh_test_check_eq(test, g_enters, 0);
    lh_critical_set_leave_cb(&critical, fake_leave);
    lh_critical_set_enter_cb(&critical, lh_null);
    lh_test_check(test, lh_critical_is_empty(&critical));
}

lh_void
critical_enter_nests_and_each_leave_takes_its_own_token(lh_test_t *test)
{
    const lh_critical_t critical = lh_critical_initializer(fake_enter, fake_leave);
    g_depth = 0;
    const lh_usize_t outer = lh_critical_enter(&critical);
    const lh_usize_t inner = lh_critical_enter(&critical);
    lh_test_check_eq(test, g_depth, 2);
    lh_critical_leave(&critical, inner);
    lh_test_check_eq(test, g_last_leave, inner);
    lh_critical_leave(&critical, outer);
    lh_test_check_eq(test, g_last_leave, outer);
    lh_test_check_eq(test, g_depth, 0);
}

lh_void
critical_assign_copies_both_calls(lh_test_t *test)
{
    const lh_critical_t full = lh_critical_initializer(fake_enter, fake_leave);
    lh_critical_t critical = lh_critical_empty_initializer();
    lh_critical_assign(&critical, &full);
    lh_test_check_eq(test, lh_critical_get_enter_cb(&critical), fake_enter);
    lh_test_check_eq(test, lh_critical_get_leave_cb(&critical), fake_leave);
}

lh_void
critical_death_rejects_null_section(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_critical_get_enter_cb(lh_null));
    lh_test_check_death_of_assert(test, lh_critical_enter(lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(critical_empty_initializer, is_empty_and_does_nothing),
    lh_test_entry_of(critical_initializer, holds_both_calls),
    lh_test_entry_of(critical_set, one_missing_call_makes_it_empty),
    lh_test_entry_of(critical_enter, nests_and_each_leave_takes_its_own_token),
    lh_test_entry_of(critical_assign, copies_both_calls),
    lh_test_entry_of(critical_death, rejects_null_section),
};

const lh_test_list_t lh_core_critical_tests = lh_test_list_initializer(entries);
