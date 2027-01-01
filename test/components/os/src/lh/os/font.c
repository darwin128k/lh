/**
 * @file font.c
 * @brief Tests for `lh/os/font.h` and `lh/os/font/backend/system.h`.
 */

#include <lh/os/font.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

#if LH_LIBRARY_OPTION_OS_WINDOW
#    include <lh/os/font/backend/system.h>
#    include <lh/os/system/fs/file.h>
#endif

struct fake_font_ctx
{
    lh_u32_t find_calls;
    lh_os_font_family_t last_family;
    lh_os_font_style_t last_style;
};

typedef struct fake_font_ctx fake_font_ctx_t;

lh_bool_t
fake_find(lh_ptr context, lh_os_font_family_t family, lh_os_font_style_t style, lh_str_t *out_path)
{
    fake_font_ctx_t *ctx = lh_ptr_rcast(fake_font_ctx_t, context);
    ++ctx->find_calls;
    ctx->last_family = family;
    ctx->last_style = style;
    lh_str_assign_view(out_path, lh_str_view_lit("/fonts/mock.ttf"));
    return lh_bool_true;
}

lh_void
os_font_empty_font_without_backend_returns_false(lh_test_t *test)
{
    lh_os_font_t font;
    lh_str_t out;

    lh_os_font_init(lh_addr_of(font), lh_null, lh_null);
    lh_str_init(lh_addr_of(out));

    lh_test_check_eq(test,
                     lh_os_font_try_find(lh_addr_of(font), lh_os_font_family_ui,
                                         lh_os_font_style_regular, lh_addr_of(out)),
                     lh_bool_false);

    lh_str_deinit(lh_addr_of(out));
}

lh_void
os_font_custom_backend_dispatches_find(lh_test_t *test)
{
    lh_os_font_backend_t backend;
    lh_os_font_t font;
    fake_font_ctx_t ctx = {0U, lh_os_font_family_ui, lh_os_font_style_regular};
    lh_str_t out;

    lh_str_init(lh_addr_of(out));
    lh_os_font_backend_init(lh_addr_of(backend));
    lh_os_font_backend_set_find(lh_addr_of(backend), fake_find);
    lh_os_font_init(lh_addr_of(font), lh_addr_of(backend), lh_addr_of(ctx));

    lh_test_check_eq(test,
                     lh_os_font_try_find(lh_addr_of(font), lh_os_font_family_mono,
                                         lh_os_font_style_bold, lh_addr_of(out)),
                     lh_bool_true);
    lh_test_check_text_eq(test, lh_str_get_data(lh_addr_of(out)), "/fonts/mock.ttf");
    lh_test_check_eq(test, ctx.find_calls, 1U);
    lh_test_check_eq(test, ctx.last_family, lh_os_font_family_mono);
    lh_test_check_eq(test, ctx.last_style, lh_os_font_style_bold);

    lh_str_deinit(lh_addr_of(out));
}

#if LH_LIBRARY_OPTION_OS_WINDOW
lh_void
os_font_system_backend_finds_ui_and_mono_fonts(lh_test_t *test)
{
    lh_os_font_backend_t backend;
    lh_os_font_t font;
    lh_str_t out;

    lh_str_init(lh_addr_of(out));
    lh_str_assign_view(lh_addr_of(out), lh_str_view_lit("stale"));
    lh_os_font_backend_system_init(lh_addr_of(backend));
    lh_os_font_init(lh_addr_of(font), lh_addr_of(backend), lh_null);

    lh_test_check(test, lh_os_font_backend_get_find(lh_addr_of(backend)) != lh_null);
    if (lh_os_font_try_find(lh_addr_of(font), lh_os_font_family_ui, lh_os_font_style_regular,
                            lh_addr_of(out)))
    {
        /* The answer replaces what out held, and names a file that opens. */
        const lh_os_system_fs_file_handle_t file =
            lh_os_system_fs_file_open(lh_str_get_data(lh_addr_of(out)), lh_fs_file_mode_read);

        lh_test_at_text(test, lh_str_get_data(lh_addr_of(out)));
        lh_test_check_ne(test, file, LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID);
        lh_os_system_fs_file_close(file);
    }
    lh_str_deinit(lh_addr_of(out));
}
#endif

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_font, empty_font_without_backend_returns_false),
    lh_test_entry_of(os_font, custom_backend_dispatches_find),
#if LH_LIBRARY_OPTION_OS_WINDOW
    lh_test_entry_of(os_font, system_backend_finds_ui_and_mono_fonts),
#endif /* LH_LIBRARY_OPTION_OS_WINDOW */
};

const lh_test_list_t lh_os_font_tests = lh_test_list_initializer(entries);
