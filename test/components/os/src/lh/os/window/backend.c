/**
 * @file backend.c
 * @brief Tests for `lh/os/window.h` — the table a backend fills.
 *
 * The table is a brick of its own: every slot starts empty, each one reads
 * back what was stored, and the table is usable only when every required
 * slot is set. The system backend, where there is one, fills all of them.
 */

#include <lh/config.h>
#include <lh/os/window.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

#if LH_LIBRARY_OPTION_OS_WINDOW
#    include <lh/os/window/backend/system.h>
#endif

lh_bool_t
test_open(lh_ptr unused, lh_os_window_t *unused_2, const lh_char_t *unused_3, int unused_4,
          int unused_5, lh_os_window_t *unused_6)
{
    (lh_void) unused;
    (lh_void) unused_2;
    (lh_void) unused_3;
    (lh_void) unused_4;
    (lh_void) unused_5;
    (lh_void) unused_6;
    return lh_bool_false;
}

lh_void
test_close(lh_ptr unused, lh_os_window_t *unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
}

lh_tick_t
window_backend_test_now(lh_ptr unused)
{
    (lh_void) unused;
    return 0U;
}

lh_void
test_set_timer(lh_ptr unused, lh_os_window_t *unused_2, lh_u32_t unused_3)
{
    (lh_void) unused;
    (lh_void) unused_2;
    (lh_void) unused_3;
}

lh_void
test_set_enabled(lh_ptr unused, lh_os_window_t *unused_2, lh_bool_t unused_3)
{
    (lh_void) unused;
    (lh_void) unused_2;
    (lh_void) unused_3;
}

lh_void
test_minimize(lh_ptr unused, lh_os_window_t *unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
}

lh_void
test_set_maximized(lh_ptr unused, lh_os_window_t *unused_2, lh_bool_t unused_3)
{
    (lh_void) unused;
    (lh_void) unused_2;
    (lh_void) unused_3;
}

lh_void
test_set_corner_radius(lh_ptr unused, lh_os_window_t *unused_2, int unused_3)
{
    (lh_void) unused;
    (lh_void) unused_2;
    (lh_void) unused_3;
}

lh_bool_t
test_get_client_size(lh_ptr unused, const lh_os_window_t *unused_2, int *unused_3, int *unused_4)
{
    (lh_void) unused;
    (lh_void) unused_2;
    (lh_void) unused_3;
    (lh_void) unused_4;
    return lh_bool_false;
}

lh_bool_t
test_get_position(lh_ptr unused, const lh_os_window_t *unused_2, int *unused_3, int *unused_4)
{
    (lh_void) unused;
    (lh_void) unused_2;
    (lh_void) unused_3;
    (lh_void) unused_4;
    return lh_bool_false;
}

lh_u64_t
test_now_us(lh_ptr unused)
{
    (lh_void) unused;
    return 0U;
}

lh_void
test_set_topmost(lh_ptr unused, lh_os_window_t *unused_2, lh_bool_t unused_3)
{
    (lh_void) unused;
    (lh_void) unused_2;
    (lh_void) unused_3;
}

lh_void
test_set_icon(lh_ptr unused, lh_os_window_t *unused_2, const lh_os_window_surface_t *unused_3)
{
    (lh_void) unused;
    (lh_void) unused_2;
    (lh_void) unused_3;
}

lh_void
test_start_move(lh_ptr unused, lh_os_window_t *unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
}

lh_bool_t
test_get_work_area(lh_ptr unused, lh_math_rect_t *unused_2)
{
    (lh_void) unused;
    (lh_void) unused_2;
    return lh_bool_false;
}

lh_void
os_window_backend_a_new_table_has_every_slot_empty(lh_test_t *test)
{
    lh_os_window_backend_t table;

    lh_os_window_backend_init(&table);
    lh_test_check(test, lh_os_window_backend_get_open(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_close(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_now(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_timer(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_enabled(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_minimize(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_maximized(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_corner_radius(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_get_client_size(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_get_position(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_now_us(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_topmost(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_icon(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_start_move(&table) == lh_null);
    lh_test_check(test, lh_os_window_backend_get_get_work_area(&table) == lh_null);
    lh_test_check_eq(test, lh_os_window_backend_is_complete(&table), lh_bool_false);
}

lh_void
os_window_backend_every_slot_reads_back_what_was_stored(lh_test_t *test)
{
    lh_os_window_backend_t table;

    lh_os_window_backend_init(&table);
    lh_os_window_backend_set_open(&table, test_open);
    lh_test_check(test, lh_os_window_backend_get_open(&table) == test_open);
    lh_os_window_backend_set_close(&table, test_close);
    lh_test_check(test, lh_os_window_backend_get_close(&table) == test_close);
    lh_os_window_backend_set_now(&table, window_backend_test_now);
    lh_test_check(test, lh_os_window_backend_get_now(&table) == window_backend_test_now);
    lh_os_window_backend_set_set_timer(&table, test_set_timer);
    lh_test_check(test, lh_os_window_backend_get_set_timer(&table) == test_set_timer);
    lh_os_window_backend_set_set_enabled(&table, test_set_enabled);
    lh_test_check(test, lh_os_window_backend_get_set_enabled(&table) == test_set_enabled);
    lh_os_window_backend_set_minimize(&table, test_minimize);
    lh_test_check(test, lh_os_window_backend_get_minimize(&table) == test_minimize);
    lh_os_window_backend_set_set_maximized(&table, test_set_maximized);
    lh_test_check(test, lh_os_window_backend_get_set_maximized(&table) == test_set_maximized);
    lh_os_window_backend_set_set_corner_radius(&table, test_set_corner_radius);
    lh_test_check(test,
                  lh_os_window_backend_get_set_corner_radius(&table) == test_set_corner_radius);
    lh_os_window_backend_set_get_client_size(&table, test_get_client_size);
    lh_test_check(test, lh_os_window_backend_get_get_client_size(&table) == test_get_client_size);
    lh_os_window_backend_set_get_position(&table, test_get_position);
    lh_test_check(test, lh_os_window_backend_get_get_position(&table) == test_get_position);
    lh_os_window_backend_set_now_us(&table, test_now_us);
    lh_test_check(test, lh_os_window_backend_get_now_us(&table) == test_now_us);
    lh_os_window_backend_set_set_topmost(&table, test_set_topmost);
    lh_test_check(test, lh_os_window_backend_get_set_topmost(&table) == test_set_topmost);
    lh_os_window_backend_set_set_icon(&table, test_set_icon);
    lh_test_check(test, lh_os_window_backend_get_set_icon(&table) == test_set_icon);
    lh_os_window_backend_set_start_move(&table, test_start_move);
    lh_test_check(test, lh_os_window_backend_get_start_move(&table) == test_start_move);
    lh_os_window_backend_set_get_work_area(&table, test_get_work_area);
    lh_test_check(test, lh_os_window_backend_get_get_work_area(&table) == test_get_work_area);
    lh_test_check_eq(test, lh_os_window_backend_is_complete(&table), lh_bool_true);
}

lh_void
os_window_backend_the_table_is_complete_only_with_every_required_slot(lh_test_t *test)
{
    {
        lh_os_window_backend_t table;

        lh_os_window_backend_init(&table);
        lh_os_window_backend_set_close(&table, test_close);
        lh_os_window_backend_set_now(&table, window_backend_test_now);
        /* Without `open`. */
        lh_test_check_eq(test, lh_os_window_backend_is_complete(&table), lh_bool_false);
    }
    {
        lh_os_window_backend_t table;

        lh_os_window_backend_init(&table);
        lh_os_window_backend_set_open(&table, test_open);
        lh_os_window_backend_set_now(&table, window_backend_test_now);
        /* Without `close`. */
        lh_test_check_eq(test, lh_os_window_backend_is_complete(&table), lh_bool_false);
    }
    {
        lh_os_window_backend_t table;

        lh_os_window_backend_init(&table);
        lh_os_window_backend_set_open(&table, test_open);
        lh_os_window_backend_set_close(&table, test_close);
        /* Without `now`. */
        lh_test_check_eq(test, lh_os_window_backend_is_complete(&table), lh_bool_false);
    }
}

#if LH_LIBRARY_OPTION_OS_WINDOW

lh_void
os_window_backend_the_system_backend_fills_every_slot(lh_test_t *test)
{
    lh_os_window_backend_t table;

    lh_os_window_backend_system_init(&table);
    lh_test_check(test, lh_os_window_backend_get_open(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_close(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_now(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_timer(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_enabled(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_minimize(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_maximized(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_corner_radius(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_get_client_size(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_get_position(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_now_us(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_topmost(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_set_icon(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_start_move(&table) != lh_null);
    lh_test_check(test, lh_os_window_backend_get_get_work_area(&table) != lh_null);
    lh_test_check_eq(test, lh_os_window_backend_is_complete(&table), lh_bool_true);
}

#endif

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_window_backend, a_new_table_has_every_slot_empty),
    lh_test_entry_of(os_window_backend, every_slot_reads_back_what_was_stored),
    lh_test_entry_of(os_window_backend, the_table_is_complete_only_with_every_required_slot),
#if LH_LIBRARY_OPTION_OS_WINDOW
    lh_test_entry_of(os_window_backend, the_system_backend_fills_every_slot),
#endif /* LH_LIBRARY_OPTION_OS_WINDOW */
};

const lh_test_list_t lh_os_window_backend_tests = lh_test_list_initializer(entries);
