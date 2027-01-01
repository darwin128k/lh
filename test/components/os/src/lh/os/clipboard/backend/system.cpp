/**
 * @file system.cpp
 * @brief Tests for `lh/os/clipboard/backend/system.h`.
 */

#include <lh/test/cpp.h>

#include <lh/config.h>

#if LH_LIBRARY_OPTION_OS_WINDOW

#    include <lh/os/clipboard/backend/system.h>

TEST(os_clipboard, system_backend_init_populates_all_slots)
{
    lh_clipboard_backend_t backend;

    lh_os_clipboard_backend_system_init(lh_addr_of(backend));

    EXPECT_NE(lh_clipboard_backend_get_has_text(lh_addr_of(backend)), lh_null);
    EXPECT_NE(lh_clipboard_backend_get_get_text(lh_addr_of(backend)), lh_null);
    EXPECT_NE(lh_clipboard_backend_get_set_text(lh_addr_of(backend)), lh_null);
}

#endif /* LH_LIBRARY_OPTION_OS_WINDOW */
