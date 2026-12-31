/**
 * @file dialog.h
 * @brief Native OS file/folder dialog contract implemented by each window backend.
 *
 * Requires ::LH_LIBRARY_OPTION_OS_WINDOW.
 */

#ifndef LH_OS_SYSTEM_DIALOG_H
#define LH_OS_SYSTEM_DIALOG_H

#include <lh/config/require.h>
#include <lh/core/str.h>
#include <lh/os/dialog/buttons.h>
#include <lh/os/dialog/choice.h>
#include <lh/os/system/window/handle.h>

lh_config_require(LH_LIBRARY_OPTION_OS_WINDOW, "lh/os/system/dialog.h");

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Show the native open-file dialog and store the chosen UTF-8 path in
 *        @p out_path.
 */
lh_bool_t
lh_os_system_dialog_try_open_file(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                  lh_str_view_t filter_label, lh_str_view_t extensions,
                                  lh_str_t *out_path);

/**
 * @brief Show the native save-file dialog and store the chosen UTF-8 path in
 *        @p out_path.
 */
lh_bool_t
lh_os_system_dialog_try_save_file(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                  lh_str_view_t default_name, lh_str_view_t filter_label,
                                  lh_str_view_t extensions, lh_str_t *out_path);

/**
 * @brief Show the native open-folder dialog and store the chosen UTF-8 path
 *        in @p out_path.
 */
lh_bool_t
lh_os_system_dialog_try_open_folder(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                    lh_str_t *out_path);

/**
 * @brief Show a native modal message/confirmation dialog and return the
 *        user's choice.
 */
lh_os_dialog_choice_t
lh_os_system_dialog_message(lh_os_system_window_handle_t owner, lh_str_view_t title,
                            lh_str_view_t text, lh_os_dialog_buttons_t buttons);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_SYSTEM_DIALOG_H */
