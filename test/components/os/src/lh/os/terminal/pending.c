#include <string.h>

#include <lh/os/terminal/pending.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
os_terminal_pending_starts_with_nothing(lh_test_t *test)
{
    lh_os_terminal_pending_t pending;
    lh_char_t out[4];

    lh_os_terminal_pending_init(&pending);
    lh_test_check_eq(test, lh_os_terminal_pending_get_size(&pending), 0U);
    lh_test_check_eq(test, lh_os_terminal_pending_take(&pending, out, sizeof(out)), 0U);
}

lh_void
os_terminal_pending_gives_the_oldest_first_and_keeps_what_has_no_room(lh_test_t *test)
{
    lh_os_terminal_pending_t pending;
    lh_char_t out[4] = {0};

    lh_os_terminal_pending_init(&pending);
    lh_os_terminal_pending_put(&pending, "abcd", 4U);
    lh_test_check_eq(test, lh_os_terminal_pending_take(&pending, out, 1U), 1U);
    lh_test_check_eq(test, out[0], 'a');
    lh_test_check_eq(test, lh_os_terminal_pending_take(&pending, out, 2U), 2U);
    lh_test_check_eq(test, memcmp(out, "bc", 2U), 0);
    lh_test_check_eq(test, lh_os_terminal_pending_take(&pending, out, sizeof(out)), 1U);
    lh_test_check_eq(test, out[0], 'd');
    lh_test_check_eq(test, lh_os_terminal_pending_get_size(&pending), 0U);
}

lh_void
os_terminal_pending_a_new_character_replaces_the_old(lh_test_t *test)
{
    lh_os_terminal_pending_t pending;
    lh_char_t out[4] = {0};

    lh_os_terminal_pending_init(&pending);
    lh_os_terminal_pending_put(&pending, "abc", 3U);
    lh_os_terminal_pending_put(&pending, "x", 1U);
    lh_test_check_eq(test, lh_os_terminal_pending_take(&pending, out, sizeof(out)), 1U);
    lh_test_check_eq(test, out[0], 'x');
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_terminal_pending, starts_with_nothing),
    lh_test_entry_of(os_terminal_pending, gives_the_oldest_first_and_keeps_what_has_no_room),
    lh_test_entry_of(os_terminal_pending, a_new_character_replaces_the_old),
};

const lh_test_list_t lh_os_terminal_pending_tests = lh_test_list_initializer(entries);
