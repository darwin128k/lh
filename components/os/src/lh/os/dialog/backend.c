/**
 * @file backend.c
 * @brief Implementation of `lh/os/dialog/backend.h`.
 */

#include <lh/os/dialog/backend.h>

#include <lh/core/assert/runtime.h>

lh_os_dialog_backend_open_file_fn *
lh_os_dialog_backend_get_open_file(const lh_os_dialog_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->open_file;
}

lh_void
lh_os_dialog_backend_set_open_file(lh_os_dialog_backend_t *self,
                                   lh_os_dialog_backend_open_file_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->open_file = fn;
}

lh_os_dialog_backend_save_file_fn *
lh_os_dialog_backend_get_save_file(const lh_os_dialog_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->save_file;
}

lh_void
lh_os_dialog_backend_set_save_file(lh_os_dialog_backend_t *self,
                                   lh_os_dialog_backend_save_file_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->save_file = fn;
}

lh_os_dialog_backend_open_folder_fn *
lh_os_dialog_backend_get_open_folder(const lh_os_dialog_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->open_folder;
}

lh_void
lh_os_dialog_backend_set_open_folder(lh_os_dialog_backend_t *self,
                                     lh_os_dialog_backend_open_folder_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->open_folder = fn;
}

lh_os_dialog_backend_message_fn *
lh_os_dialog_backend_get_message(const lh_os_dialog_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->message;
}

lh_void
lh_os_dialog_backend_set_message(lh_os_dialog_backend_t *self, lh_os_dialog_backend_message_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->message = fn;
}

lh_void
lh_os_dialog_backend_init(lh_os_dialog_backend_t *self)
{
    lh_os_dialog_backend_set_open_file(self, lh_null);
    lh_os_dialog_backend_set_save_file(self, lh_null);
    lh_os_dialog_backend_set_open_folder(self, lh_null);
    lh_os_dialog_backend_set_message(self, lh_null);
}
