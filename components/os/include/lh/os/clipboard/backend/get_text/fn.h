/**
 * @file fn.h
 * @brief Function type ::lh_os_clipboard_backend_get_text_fn.
 */

#ifndef LH_OS_CLIPBOARD_BACKEND_GET_TEXT_FN_H
#define LH_OS_CLIPBOARD_BACKEND_GET_TEXT_FN_H

#include <lh/core/str.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_clipboard_backend_get_text_fn
 * @brief Read the clipboard's current UTF-8 text into @p out_text.
 *
 * On success @p out_text holds a copy of the clipboard's UTF-8 text. On failure
 * (empty clipboard, non-text contents, or system error) returns ::lh_bool_false.
 *
 * @param context  The backend's context.
 * @param out_text Caller-owned string receiving the text; must not be ::lh_null.
 * @return ::lh_bool_true on success; ::lh_bool_false otherwise.
 */
typedef lh_bool_t(lh_os_clipboard_backend_get_text_fn)(lh_ptr context, lh_str_t *out_text);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_CLIPBOARD_BACKEND_GET_TEXT_FN_H */
