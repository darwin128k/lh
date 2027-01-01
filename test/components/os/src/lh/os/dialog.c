/**
 * @file dialog.c
 * @brief Tests for `lh/os/dialog.h` and `lh/os/dialog/backend/system.h`.
 */

#include <lh/os/dialog.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

#if LH_LIBRARY_OPTION_OS_WINDOW
#    include <lh/os/dialog/backend/system.h>
#endif

struct fake_dialog_ctx
{
    lh_u32_t open_calls;
    lh_u32_t save_calls;
    lh_u32_t folder_calls;
    lh_u32_t message_calls;
    lh_os_dialog_choice_t next_choice;
};

typedef struct fake_dialog_ctx fake_dialog_ctx_t;

lh_bool_t
fake_open_file(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title,
               lh_str_view_t filter_label, lh_str_view_t extensions, lh_str_t *out_path)
{
    (lh_void) owner;
    (lh_void) title;
    (lh_void) filter_label;
    (lh_void) extensions;
    fake_dialog_ctx_t *ctx = lh_ptr_rcast(fake_dialog_ctx_t, context);
    ++ctx->open_calls;
    lh_str_assign_view(out_path, lh_str_view_lit("/tmp/readme.md"));
    return lh_bool_true;
}

lh_bool_t
fake_save_file(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title,
               lh_str_view_t default_name, lh_str_view_t filter_label, lh_str_view_t extensions,
               lh_str_t *out_path)
{
    (lh_void) owner;
    (lh_void) title;
    (lh_void) filter_label;
    (lh_void) extensions;
    fake_dialog_ctx_t *ctx = lh_ptr_rcast(fake_dialog_ctx_t, context);
    ++ctx->save_calls;
    lh_str_assign_view(out_path, default_name);
    return lh_bool_true;
}

lh_bool_t
fake_open_folder(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title, lh_str_t *out_path)
{
    (lh_void) owner;
    (lh_void) title;
    fake_dialog_ctx_t *ctx = lh_ptr_rcast(fake_dialog_ctx_t, context);
    ++ctx->folder_calls;
    lh_str_assign_view(out_path, lh_str_view_lit("/tmp/notes"));
    return lh_bool_true;
}

lh_os_dialog_choice_t
fake_message(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title, lh_str_view_t text,
             lh_os_dialog_buttons_t buttons)
{
    (lh_void) owner;
    (lh_void) title;
    (lh_void) text;
    (lh_void) buttons;
    fake_dialog_ctx_t *ctx = lh_ptr_rcast(fake_dialog_ctx_t, context);
    ++ctx->message_calls;
    return ctx->next_choice;
}

lh_void
os_dialog_empty_dialog_without_backend_returns_false(lh_test_t *test)
{
    lh_os_dialog_t dialog;
    lh_str_t out;

    lh_os_dialog_init(lh_addr_of(dialog), lh_null, lh_null);
    lh_str_init(lh_addr_of(out));

    lh_test_check_eq(test,
                     lh_os_dialog_try_open_file(lh_addr_of(dialog), lh_null,
                                                lh_str_view_lit("Open"), lh_str_view_lit("MD"),
                                                lh_str_view_lit("md"), lh_addr_of(out)),
                     lh_bool_false);
    lh_test_check_eq(test,
                     lh_os_dialog_try_save_file(lh_addr_of(dialog), lh_null,
                                                lh_str_view_lit("Save"), lh_str_view_lit("a.md"),
                                                lh_str_view_lit("MD"), lh_str_view_lit("md"),
                                                lh_addr_of(out)),
                     lh_bool_false);
    lh_test_check_eq(test,
                     lh_os_dialog_try_open_folder(lh_addr_of(dialog), lh_null,
                                                  lh_str_view_lit("Folder"), lh_addr_of(out)),
                     lh_bool_false);
    lh_test_check_eq(test,
                     lh_os_dialog_message(lh_addr_of(dialog), lh_null, lh_str_view_lit("Title"),
                                          lh_str_view_lit("Body"), lh_os_dialog_buttons_ok),
                     lh_os_dialog_choice_none);
    lh_test_check_eq(test,
                     lh_os_dialog_confirm(lh_addr_of(dialog), lh_null, lh_str_view_lit("Title"),
                                          lh_str_view_lit("Question?")),
                     lh_bool_false);

    lh_str_deinit(lh_addr_of(out));
}

lh_void
os_dialog_custom_backend_dispatches_all_slots(lh_test_t *test)
{
    lh_os_dialog_backend_t backend;
    lh_os_dialog_t dialog;
    fake_dialog_ctx_t ctx = {0U, 0U, 0U, 0U, lh_os_dialog_choice_yes};
    lh_str_t out;

    lh_str_init(lh_addr_of(out));
    lh_os_dialog_backend_init(lh_addr_of(backend));
    lh_os_dialog_backend_set_open_file(lh_addr_of(backend), fake_open_file);
    lh_os_dialog_backend_set_save_file(lh_addr_of(backend), fake_save_file);
    lh_os_dialog_backend_set_open_folder(lh_addr_of(backend), fake_open_folder);
    lh_os_dialog_backend_set_message(lh_addr_of(backend), fake_message);
    lh_os_dialog_init(lh_addr_of(dialog), lh_addr_of(backend), lh_addr_of(ctx));

    lh_test_check_eq(test,
                     lh_os_dialog_try_open_file(lh_addr_of(dialog), lh_null,
                                                lh_str_view_lit("Open"), lh_str_view_lit("MD"),
                                                lh_str_view_lit("md"), lh_addr_of(out)),
                     lh_bool_true);
    lh_test_check_text_eq(test, lh_str_get_data(lh_addr_of(out)), "/tmp/readme.md");

    lh_test_check_eq(test,
                     lh_os_dialog_try_save_file(lh_addr_of(dialog), lh_null,
                                                lh_str_view_lit("Save"), lh_str_view_lit("doc.md"),
                                                lh_str_view_lit("MD"), lh_str_view_lit("md"),
                                                lh_addr_of(out)),
                     lh_bool_true);
    lh_test_check_text_eq(test, lh_str_get_data(lh_addr_of(out)), "doc.md");

    lh_test_check_eq(test,
                     lh_os_dialog_try_open_folder(lh_addr_of(dialog), lh_null,
                                                  lh_str_view_lit("Folder"), lh_addr_of(out)),
                     lh_bool_true);
    lh_test_check_text_eq(test, lh_str_get_data(lh_addr_of(out)), "/tmp/notes");

    lh_test_check_eq(test, ctx.open_calls, 1U);
    lh_test_check_eq(test, ctx.save_calls, 1U);
    lh_test_check_eq(test, ctx.folder_calls, 1U);

    lh_test_check_eq(test,
                     lh_os_dialog_confirm(lh_addr_of(dialog), lh_null, lh_str_view_lit("Save"),
                                          lh_str_view_lit("Save changes?")),
                     lh_bool_true);
    ctx.next_choice = lh_os_dialog_choice_cancel;
    lh_test_check_eq(test,
                     lh_os_dialog_message(lh_addr_of(dialog), lh_null, lh_str_view_lit("Save"),
                                          lh_str_view_lit("Save changes?"),
                                          lh_os_dialog_buttons_yes_no_cancel),
                     lh_os_dialog_choice_cancel);
    lh_test_check_eq(test, ctx.message_calls, 2U);

    lh_str_deinit(lh_addr_of(out));
}

#if LH_LIBRARY_OPTION_OS_WINDOW
lh_void
os_dialog_system_backend_init_populates_all_slots(lh_test_t *test)
{
    lh_os_dialog_backend_t backend;

    lh_os_dialog_backend_system_init(lh_addr_of(backend));

    lh_test_check(test, lh_os_dialog_backend_get_open_file(lh_addr_of(backend)) != lh_null);
    lh_test_check(test, lh_os_dialog_backend_get_save_file(lh_addr_of(backend)) != lh_null);
    lh_test_check(test, lh_os_dialog_backend_get_open_folder(lh_addr_of(backend)) != lh_null);
    lh_test_check(test, lh_os_dialog_backend_get_message(lh_addr_of(backend)) != lh_null);
}
#endif

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_dialog, empty_dialog_without_backend_returns_false),
    lh_test_entry_of(os_dialog, custom_backend_dispatches_all_slots),
#if LH_LIBRARY_OPTION_OS_WINDOW
    lh_test_entry_of(os_dialog, system_backend_init_populates_all_slots),
#endif /* LH_LIBRARY_OPTION_OS_WINDOW */
};

const lh_test_list_t lh_os_dialog_tests = lh_test_list_initializer(entries);
