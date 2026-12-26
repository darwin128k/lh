/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_set_topmost_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_SET_TOPMOST_FN_H
#define LH_OS_WINDOW_BACKEND_SET_TOPMOST_FN_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_set_topmost_fn
 * @brief Keep @p window above the others, or put it back among them.
 *
 * Optional. Without it ::lh_os_window_set_topmost does nothing.
 *
 * @param context The backend's context.
 * @param window  The window; open.
 * @param topmost Whether it stays above.
 */
typedef lh_void(lh_os_window_backend_set_topmost_fn)(lh_ptr context, struct lh_os_window *window,
                                                     lh_bool_t topmost);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_SET_TOPMOST_FN_H */
