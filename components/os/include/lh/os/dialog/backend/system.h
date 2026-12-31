/**
 * @file system.h
 * @brief The system backend of file/folder dialogs: ::lh_os_dialog_backend_t
 *        over `lh/os/system/dialog.h`.
 *
 * Translates an optional ::lh_os_window_t owner into its native handle via
 * ::lh_os_window_backend_system_get_handle and forwards to the platform's
 * native dialog implementation. The context pointer is unused.
 *
 * Requires ::LH_LIBRARY_OPTION_OS_WINDOW.
 */

#ifndef LH_OS_DIALOG_BACKEND_SYSTEM_H
#define LH_OS_DIALOG_BACKEND_SYSTEM_H

#include <lh/config/require.h>
#include <lh/os/dialog/backend.h>

lh_config_require(LH_LIBRARY_OPTION_OS_WINDOW, "lh/os/dialog/backend/system.h");

LH_COMPILER_EXTERN_C_BEGIN

/** @brief `open_file`: ::lh_os_system_dialog_try_open_file. */
lh_bool_t
lh_os_dialog_backend_system_open_file(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title,
                                      lh_str_view_t filter_label, lh_str_view_t extensions,
                                      lh_str_t *out_path);

/** @brief `save_file`: ::lh_os_system_dialog_try_save_file. */
lh_bool_t
lh_os_dialog_backend_system_save_file(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title,
                                      lh_str_view_t default_name, lh_str_view_t filter_label,
                                      lh_str_view_t extensions, lh_str_t *out_path);

/** @brief `open_folder`: ::lh_os_system_dialog_try_open_folder. */
lh_bool_t
lh_os_dialog_backend_system_open_folder(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title,
                                        lh_str_t *out_path);

/** @brief `message`: ::lh_os_system_dialog_message. */
lh_os_dialog_choice_t
lh_os_dialog_backend_system_message(lh_ptr context, lh_os_window_t *owner, lh_str_view_t title,
                                    lh_str_view_t text, lh_os_dialog_buttons_t buttons);

/**
 * @brief Populate @p backend with the system dialog slots.
 *
 * @param backend Table to initialize; checked by ::lh_assert_runtime_ref.
 */
lh_void
lh_os_dialog_backend_system_init(lh_os_dialog_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_DIALOG_BACKEND_SYSTEM_H */
