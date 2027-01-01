/**
 * @file backend.c
 * @brief Tests for `lh/os/app/backend.h` — the table a backend fills.
 *
 * The table is a brick of its own: every slot starts empty, each one reads
 * back what was stored, and the table is usable only when every required
 * slot is set. The system backend, where there is one, fills all of them.
 */

#include <lh/config.h>
#include <lh/os/app/backend.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

#if LH_LIBRARY_OPTION_OS_WINDOW
#    include <lh/os/app/backend/system.h>
#endif

lh_tick_t
backend_test_now(lh_ptr unused)
{
    (lh_void) unused;
    return 0U;
}

lh_bool_t
test_wait(lh_ptr unused, lh_tick_t unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
    return lh_bool_false;
}

lh_void
test_wake(lh_ptr unused)
{
    (lh_void) unused;
}

lh_void
os_app_backend_a_new_table_has_every_slot_empty(lh_test_t *test)
{
    lh_os_app_backend_t table;

    lh_os_app_backend_init(&table);
    lh_test_check(test, lh_os_app_backend_get_now(&table) == lh_null);
    lh_test_check(test, lh_os_app_backend_get_wait(&table) == lh_null);
    lh_test_check(test, lh_os_app_backend_get_wake(&table) == lh_null);
    lh_test_check_eq(test, lh_os_app_backend_is_complete(&table), lh_bool_false);
}

lh_void
os_app_backend_every_slot_reads_back_what_was_stored(lh_test_t *test)
{
    lh_os_app_backend_t table;

    lh_os_app_backend_init(&table);
    lh_os_app_backend_set_now(&table, backend_test_now);
    lh_test_check(test, lh_os_app_backend_get_now(&table) == backend_test_now);
    lh_os_app_backend_set_wait(&table, test_wait);
    lh_test_check(test, lh_os_app_backend_get_wait(&table) == test_wait);
    lh_os_app_backend_set_wake(&table, test_wake);
    lh_test_check(test, lh_os_app_backend_get_wake(&table) == test_wake);
    lh_test_check_eq(test, lh_os_app_backend_is_complete(&table), lh_bool_true);
}

lh_void
os_app_backend_the_table_is_complete_only_with_every_required_slot(lh_test_t *test)
{
    {
        lh_os_app_backend_t table;

        lh_os_app_backend_init(&table);
        lh_os_app_backend_set_wait(&table, test_wait);
        lh_os_app_backend_set_wake(&table, test_wake);
        /* Without `now`. */
        lh_test_check_eq(test, lh_os_app_backend_is_complete(&table), lh_bool_false);
    }
    {
        lh_os_app_backend_t table;

        lh_os_app_backend_init(&table);
        lh_os_app_backend_set_now(&table, backend_test_now);
        lh_os_app_backend_set_wake(&table, test_wake);
        /* Without `wait`. */
        lh_test_check_eq(test, lh_os_app_backend_is_complete(&table), lh_bool_false);
    }
    {
        lh_os_app_backend_t table;

        lh_os_app_backend_init(&table);
        lh_os_app_backend_set_now(&table, backend_test_now);
        lh_os_app_backend_set_wait(&table, test_wait);
        /* Without `wake`. */
        lh_test_check_eq(test, lh_os_app_backend_is_complete(&table), lh_bool_false);
    }
}

#if LH_LIBRARY_OPTION_OS_WINDOW

lh_void
os_app_backend_the_system_backend_fills_every_slot(lh_test_t *test)
{
    lh_os_app_backend_t table;

    lh_os_app_backend_system_init(&table);
    lh_test_check(test, lh_os_app_backend_get_now(&table) != lh_null);
    lh_test_check(test, lh_os_app_backend_get_wait(&table) != lh_null);
    lh_test_check(test, lh_os_app_backend_get_wake(&table) != lh_null);
    lh_test_check_eq(test, lh_os_app_backend_is_complete(&table), lh_bool_true);
}

#endif

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_app_backend, a_new_table_has_every_slot_empty),
    lh_test_entry_of(os_app_backend, every_slot_reads_back_what_was_stored),
    lh_test_entry_of(os_app_backend, the_table_is_complete_only_with_every_required_slot),
#if LH_LIBRARY_OPTION_OS_WINDOW
    lh_test_entry_of(os_app_backend, the_system_backend_fills_every_slot),
#endif /* LH_LIBRARY_OPTION_OS_WINDOW */
};

const lh_test_list_t lh_os_app_backend_tests = lh_test_list_initializer(entries);
