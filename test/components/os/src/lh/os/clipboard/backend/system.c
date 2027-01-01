/**
 * @file system.c
 * @brief Tests for `lh/os/clipboard/backend/system.h`.
 */

#include <lh/config.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

#if LH_LIBRARY_OPTION_OS_WINDOW

#    include <lh/os/clipboard/backend/system.h>

lh_void
os_clipboard_system_backend_init_populates_all_slots(lh_test_t *test)
{
    lh_clipboard_backend_t backend;

    lh_os_clipboard_backend_system_init(lh_addr_of(backend));

    lh_test_check(test, lh_clipboard_backend_get_has_text(lh_addr_of(backend)) != lh_null);
    lh_test_check(test, lh_clipboard_backend_get_get_text(lh_addr_of(backend)) != lh_null);
    lh_test_check(test, lh_clipboard_backend_get_set_text(lh_addr_of(backend)) != lh_null);
}

#endif /* LH_LIBRARY_OPTION_OS_WINDOW */

static const lh_test_entry_t entries[] = {
#if LH_LIBRARY_OPTION_OS_WINDOW
    lh_test_entry_of(os_clipboard, system_backend_init_populates_all_slots),
#endif /* LH_LIBRARY_OPTION_OS_WINDOW */
};

const lh_test_list_t lh_os_clipboard_backend_system_tests = lh_test_list_initializer(entries);
