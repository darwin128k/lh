/**
 * @file fn.h
 * @brief Function type ::lh_os_dialog_backend_open_folder_fn.
 */

#ifndef LH_OS_DIALOG_BACKEND_OPEN_FOLDER_FN_H
#define LH_OS_DIALOG_BACKEND_OPEN_FOLDER_FN_H

#include <lh/core/str.h>
#include <lh/os/window.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_dialog_backend_open_folder_fn
 * @brief Prompt the user to pick an existing directory and write its UTF-8 path
 *        to @p out_path.
 *
 * @param context  The backend's context.
 * @param owner    Optional parent window (may be ::lh_null).
 * @param title    Optional dialog title (empty uses platform default).
 * @param out_path Caller-owned string receiving the selected UTF-8 path.
 * @return ::lh_bool_true when a folder was chosen; ::lh_bool_false on cancel or error.
 */
typedef lh_bool_t(lh_os_dialog_backend_open_folder_fn)(lh_ptr context, lh_os_window_t *owner,
                                                       lh_str_view_t title, lh_str_t *out_path);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_DIALOG_BACKEND_OPEN_FOLDER_FN_H */
