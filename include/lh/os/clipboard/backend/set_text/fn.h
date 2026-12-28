/**
 * @file fn.h
 * @brief Function type ::lh_os_clipboard_backend_set_text_fn.
 */

#ifndef LH_OS_CLIPBOARD_BACKEND_SET_TEXT_FN_H
#define LH_OS_CLIPBOARD_BACKEND_SET_TEXT_FN_H

#include <lh/core/str/view.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_clipboard_backend_set_text_fn
 * @brief Replace the clipboard's contents with UTF-8 @p text.
 *
 * @param context The backend's context.
 * @param text    UTF-8 text to store.
 * @return ::lh_bool_true on success; ::lh_bool_false otherwise.
 */
typedef lh_bool_t(lh_os_clipboard_backend_set_text_fn)(lh_ptr context, lh_str_view_t text);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_CLIPBOARD_BACKEND_SET_TEXT_FN_H */
