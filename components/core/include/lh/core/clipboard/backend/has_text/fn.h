/**
 * @file fn.h
 * @brief Function type ::lh_clipboard_backend_has_text_fn.
 */

#ifndef LH_CLIPBOARD_BACKEND_HAS_TEXT_FN_H
#define LH_CLIPBOARD_BACKEND_HAS_TEXT_FN_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_clipboard_backend_has_text_fn
 * @brief Report whether the clipboard currently holds text.
 *
 * @param context The backend's context.
 * @return ::lh_bool_true when text is available; ::lh_bool_false otherwise.
 */
typedef lh_bool_t(lh_clipboard_backend_has_text_fn)(lh_ptr context);

LH_COMPILER_EXTERN_C_END

#endif /* LH_CLIPBOARD_BACKEND_HAS_TEXT_FN_H */
