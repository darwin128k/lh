/**
 * @file dialog.c
 * @brief Implementation of `lh/os/dialog.h`.
 */

#include <lh/os/dialog.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_os_dialog_backend_t *
lh_os_dialog_get_backend(const lh_os_dialog_t *self)
{
    lh_assert_runtime_ref(self);
    return self->backend;
}

lh_void
lh_os_dialog_set_backend(lh_os_dialog_t *self, const lh_os_dialog_backend_t *backend)
{
    lh_assert_runtime_ref(self);
    self->backend = backend;
}

lh_ptr
lh_os_dialog_get_context(const lh_os_dialog_t *self)
{
    lh_assert_runtime_ref(self);
    return self->context;
}

lh_void
lh_os_dialog_set_context(lh_os_dialog_t *self, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->context = context;
}

lh_void
lh_os_dialog_init(lh_os_dialog_t *self, const lh_os_dialog_backend_t *backend, lh_ptr context)
{
    lh_os_dialog_set_backend(self, backend);
    lh_os_dialog_set_context(self, context);
}

lh_bool_t
lh_os_dialog_try_open_file(const lh_os_dialog_t *self, lh_os_window_t *owner, lh_str_view_t title,
                           lh_str_view_t filter_label, lh_str_view_t extensions, lh_str_t *out_path)
{
    const lh_os_dialog_backend_t *backend = lh_os_dialog_get_backend(self);

    lh_assert_runtime_ref(out_path);
    lh_return_if(lh_null_eq(backend), lh_bool_false);

    lh_os_dialog_backend_open_file_fn *fn = lh_os_dialog_backend_get_open_file(backend);

    lh_return_if(lh_null_eq(fn), lh_bool_false);
    return fn(lh_os_dialog_get_context(self), owner, title, filter_label, extensions, out_path);
}

lh_bool_t
lh_os_dialog_try_save_file(const lh_os_dialog_t *self, lh_os_window_t *owner, lh_str_view_t title,
                           lh_str_view_t default_name, lh_str_view_t filter_label,
                           lh_str_view_t extensions, lh_str_t *out_path)
{
    const lh_os_dialog_backend_t *backend = lh_os_dialog_get_backend(self);

    lh_assert_runtime_ref(out_path);
    lh_return_if(lh_null_eq(backend), lh_bool_false);

    lh_os_dialog_backend_save_file_fn *fn = lh_os_dialog_backend_get_save_file(backend);

    lh_return_if(lh_null_eq(fn), lh_bool_false);
    return fn(lh_os_dialog_get_context(self), owner, title, default_name, filter_label, extensions,
              out_path);
}

lh_bool_t
lh_os_dialog_try_open_folder(const lh_os_dialog_t *self, lh_os_window_t *owner, lh_str_view_t title,
                             lh_str_t *out_path)
{
    const lh_os_dialog_backend_t *backend = lh_os_dialog_get_backend(self);

    lh_assert_runtime_ref(out_path);
    lh_return_if(lh_null_eq(backend), lh_bool_false);

    lh_os_dialog_backend_open_folder_fn *fn = lh_os_dialog_backend_get_open_folder(backend);

    lh_return_if(lh_null_eq(fn), lh_bool_false);
    return fn(lh_os_dialog_get_context(self), owner, title, out_path);
}

lh_os_dialog_choice_t
lh_os_dialog_message(const lh_os_dialog_t *self, lh_os_window_t *owner, lh_str_view_t title,
                     lh_str_view_t text, lh_os_dialog_buttons_t buttons)
{
    const lh_os_dialog_backend_t *backend = lh_os_dialog_get_backend(self);

    lh_return_if(lh_null_eq(backend), lh_os_dialog_choice_none);

    lh_os_dialog_backend_message_fn *fn = lh_os_dialog_backend_get_message(backend);

    lh_return_if(lh_null_eq(fn), lh_os_dialog_choice_none);
    return fn(lh_os_dialog_get_context(self), owner, title, text, buttons);
}

lh_bool_t
lh_os_dialog_confirm(const lh_os_dialog_t *self, lh_os_window_t *owner, lh_str_view_t title,
                     lh_str_view_t text)
{
    return lh_os_dialog_message(self, owner, title, text, lh_os_dialog_buttons_yes_no) ==
           lh_os_dialog_choice_yes;
}
