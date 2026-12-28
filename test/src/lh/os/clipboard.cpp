/**
 * @file clipboard.cpp
 * @brief Tests for `lh/os/clipboard.h` and `lh/os/clipboard/backend/memory.h`.
 */

#include <gtest/gtest.h>

#include <lh/os/clipboard.h>
#include <lh/os/clipboard/backend/memory.h>

#if LH_LIBRARY_OPTION_OS_WINDOW
#    include <lh/os/clipboard/backend/system.h>
#endif

TEST(os_clipboard, empty_clipboard_without_backend_returns_false)
{
    lh_os_clipboard_t clipboard;
    lh_str_t out;

    lh_os_clipboard_init(lh_addr_of(clipboard), lh_null, lh_null);
    lh_str_init(lh_addr_of(out));

    EXPECT_EQ(lh_os_clipboard_has_text(lh_addr_of(clipboard)), lh_bool_false);
    EXPECT_EQ(lh_os_clipboard_try_get_text(lh_addr_of(clipboard), lh_addr_of(out)), lh_bool_false);
    EXPECT_EQ(lh_os_clipboard_try_set_text(lh_addr_of(clipboard), lh_str_view_lit("hello")),
              lh_bool_false);

    lh_str_deinit(lh_addr_of(out));
}

TEST(os_clipboard, memory_backend_roundtrip_utf8)
{
    lh_os_clipboard_backend_t backend;
    lh_os_clipboard_t clipboard;
    lh_str_t storage;
    lh_str_t out;

    lh_str_init(lh_addr_of(storage));
    lh_str_init(lh_addr_of(out));
    lh_os_clipboard_backend_memory_init(lh_addr_of(backend));
    lh_os_clipboard_init(lh_addr_of(clipboard), lh_addr_of(backend), lh_addr_of(storage));

    EXPECT_EQ(lh_os_clipboard_has_text(lh_addr_of(clipboard)), lh_bool_false);
    EXPECT_EQ(lh_os_clipboard_try_get_text(lh_addr_of(clipboard), lh_addr_of(out)), lh_bool_false);

    const lh_str_view_t sample = lh_str_view_lit("Satz \xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82");

    EXPECT_EQ(lh_os_clipboard_try_set_text(lh_addr_of(clipboard), sample), lh_bool_true);
    EXPECT_EQ(lh_os_clipboard_has_text(lh_addr_of(clipboard)), lh_bool_true);
    EXPECT_EQ(lh_os_clipboard_try_get_text(lh_addr_of(clipboard), lh_addr_of(out)), lh_bool_true);
    EXPECT_STREQ(lh_str_get_data(lh_addr_of(out)), "Satz \xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82");

    EXPECT_EQ(lh_os_clipboard_try_set_text(lh_addr_of(clipboard), lh_str_view_lit("")),
              lh_bool_true);
    EXPECT_EQ(lh_os_clipboard_has_text(lh_addr_of(clipboard)), lh_bool_false);

    lh_str_deinit(lh_addr_of(out));
    lh_str_deinit(lh_addr_of(storage));
}

#if LH_LIBRARY_OPTION_OS_WINDOW
TEST(os_clipboard, system_backend_init_populates_all_slots)
{
    lh_os_clipboard_backend_t backend;

    lh_os_clipboard_backend_system_init(lh_addr_of(backend));

    EXPECT_NE(lh_os_clipboard_backend_get_has_text(lh_addr_of(backend)), lh_null);
    EXPECT_NE(lh_os_clipboard_backend_get_get_text(lh_addr_of(backend)), lh_null);
    EXPECT_NE(lh_os_clipboard_backend_get_set_text(lh_addr_of(backend)), lh_null);
}
#endif
