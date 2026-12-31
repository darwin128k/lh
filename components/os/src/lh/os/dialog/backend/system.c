/**
 * @file system.c
 * @brief Implementation of `lh/os/dialog/backend/system.h`.
 */

#include <lh/os/dialog/backend/system.h>

#include <lh/core/attribute/unused.h>
#include <lh/os/system/dialog.h>
#include <lh/os/window/backend/system.h>

lh_bool_t
lh_os_dialog_backend_system_open_file(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title,
                                      lh_str_view_t filter_label, lh_str_view_t extensions,
                                      lh_str_t *out_path)
{
    LH_ATTRIBUTE_UNUSED(context);

    lh_os_system_window_handle_t handle = LH_OS_SYSTEM_WINDOW_HANDLE_INVALID;

    if (lh_null_ne(owner))
    {
        handle = lh_os_window_backend_system_get_handle(owner);
    }
    return lh_os_system_dialog_try_open_file(handle, title, filter_label, extensions, out_path);
}

lh_bool_t
lh_os_dialog_backend_system_save_file(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title,
                                      lh_str_view_t default_name, lh_str_view_t filter_label,
                                      lh_str_view_t extensions, lh_str_t *out_path)
{
    LH_ATTRIBUTE_UNUSED(context);

    lh_os_system_window_handle_t handle = LH_OS_SYSTEM_WINDOW_HANDLE_INVALID;

    if (lh_null_ne(owner))
    {
        handle = lh_os_window_backend_system_get_handle(owner);
    }
    return lh_os_system_dialog_try_save_file(handle, title, default_name, filter_label, extensions,
                                             out_path);
}

lh_bool_t
lh_os_dialog_backend_system_open_folder(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title,
                                        lh_str_t *out_path)
{
    LH_ATTRIBUTE_UNUSED(context);

    lh_os_system_window_handle_t handle = LH_OS_SYSTEM_WINDOW_HANDLE_INVALID;

    if (lh_null_ne(owner))
    {
        handle = lh_os_window_backend_system_get_handle(owner);
    }
    return lh_os_system_dialog_try_open_folder(handle, title, out_path);
}

lh_os_dialog_choice_t
lh_os_dialog_backend_system_message(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title,
                                    lh_str_view_t text, lh_os_dialog_buttons_t buttons)
{
    LH_ATTRIBUTE_UNUSED(context);

    lh_os_system_window_handle_t handle = LH_OS_SYSTEM_WINDOW_HANDLE_INVALID;

    if (lh_null_ne(owner))
    {
        handle = lh_os_window_backend_system_get_handle(owner);
    }
    return lh_os_system_dialog_message(handle, title, text, buttons);
}

lh_void
lh_os_dialog_backend_system_init(lh_os_dialog_backend_t *backend)
{
    lh_os_dialog_backend_init(backend);
    lh_os_dialog_backend_set_open_file(backend, lh_os_dialog_backend_system_open_file);
    lh_os_dialog_backend_set_save_file(backend, lh_os_dialog_backend_system_save_file);
    lh_os_dialog_backend_set_open_folder(backend, lh_os_dialog_backend_system_open_folder);
    lh_os_dialog_backend_set_message(backend, lh_os_dialog_backend_system_message);
}
