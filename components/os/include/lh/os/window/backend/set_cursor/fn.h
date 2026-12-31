/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_set_cursor_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_SET_CURSOR_FN_H
#define LH_OS_WINDOW_BACKEND_SET_CURSOR_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>
#include <lh/os/window/cursor.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_set_cursor_fn
 * @brief Set the pointer cursor shape over @p window's client area.
 *
 * Optional. Without it ::lh_os_window_set_cursor does nothing.
 *
 * @param context The backend's context.
 * @param window  The window; open.
 * @param cursor  Desired cursor shape.
 */
typedef lh_void(lh_os_window_backend_set_cursor_fn)(lh_ptr context, struct lh_os_window *window,
                                                    lh_os_window_cursor_t cursor);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_SET_CURSOR_FN_H */
