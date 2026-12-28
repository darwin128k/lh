/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_set_title_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_SET_TITLE_FN_H
#define LH_OS_WINDOW_BACKEND_SET_TITLE_FN_H

#include <lh/core/char.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_set_title_fn
 * @brief Update the title bar text of @p window to @p title (UTF-8).
 *
 * Optional. Without it ::lh_os_window_set_title does nothing.
 *
 * @param context The backend's context.
 * @param window  The window; open.
 * @param title   Null-terminated UTF-8 title string; never ::lh_null.
 */
typedef lh_void(lh_os_window_backend_set_title_fn)(lh_ptr context, struct lh_os_window *window,
                                                   const lh_char_t *title);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_SET_TITLE_FN_H */
