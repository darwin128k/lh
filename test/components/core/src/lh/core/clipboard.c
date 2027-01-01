/**
 * @file clipboard.c
 * @brief Tests for `lh/core/clipboard.h` and `lh/core/clipboard/backend/memory.h`.
 */

#include <lh/core/clipboard.h>
#include <lh/core/clipboard/backend/memory.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
clipboard_empty_clipboard_without_backend_returns_false(lh_test_t *test)
{
    lh_clipboard_t clipboard;
    lh_str_t out;

    lh_clipboard_init(lh_addr_of(clipboard), lh_null, lh_null);
    lh_str_init(lh_addr_of(out));

    lh_test_check_eq(test, lh_clipboard_has_text(lh_addr_of(clipboard)), lh_bool_false);
    lh_test_check_eq(test, lh_clipboard_try_get_text(lh_addr_of(clipboard), lh_addr_of(out)),
                     lh_bool_false);
    lh_test_check_eq(test,
                     lh_clipboard_try_set_text(lh_addr_of(clipboard), lh_str_view_lit("hello")),
                     lh_bool_false);

    lh_str_deinit(lh_addr_of(out));
}

lh_void
clipboard_memory_backend_roundtrip_utf8(lh_test_t *test)
{
    lh_clipboard_backend_t backend;
    lh_clipboard_t clipboard;
    lh_str_t storage;
    lh_str_t out;

    lh_str_init(lh_addr_of(storage));
    lh_str_init(lh_addr_of(out));
    lh_clipboard_backend_memory_init(lh_addr_of(backend));
    lh_clipboard_init(lh_addr_of(clipboard), lh_addr_of(backend), lh_addr_of(storage));

    lh_test_check_eq(test, lh_clipboard_has_text(lh_addr_of(clipboard)), lh_bool_false);
    lh_test_check_eq(test, lh_clipboard_try_get_text(lh_addr_of(clipboard), lh_addr_of(out)),
                     lh_bool_false);

    const lh_str_view_t sample =
        lh_str_view_lit("Satz \xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82");

    lh_test_check_eq(test, lh_clipboard_try_set_text(lh_addr_of(clipboard), sample), lh_bool_true);
    lh_test_check_eq(test, lh_clipboard_has_text(lh_addr_of(clipboard)), lh_bool_true);
    lh_test_check_eq(test, lh_clipboard_try_get_text(lh_addr_of(clipboard), lh_addr_of(out)),
                     lh_bool_true);
    lh_test_check_text_eq(test, lh_str_get_data(lh_addr_of(out)),
                          "Satz \xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82");

    lh_test_check_eq(test, lh_clipboard_try_set_text(lh_addr_of(clipboard), lh_str_view_lit("")),
                     lh_bool_true);
    lh_test_check_eq(test, lh_clipboard_has_text(lh_addr_of(clipboard)), lh_bool_false);

    lh_str_deinit(lh_addr_of(out));
    lh_str_deinit(lh_addr_of(storage));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(clipboard, empty_clipboard_without_backend_returns_false),
    lh_test_entry_of(clipboard, memory_backend_roundtrip_utf8),
};

const lh_test_list_t lh_core_clipboard_tests = lh_test_list_initializer(entries);
