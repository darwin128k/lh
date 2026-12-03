/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_release_paint_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_RELEASE_PAINT_FN_H
#define LH_OS_WINDOW_BACKEND_RELEASE_PAINT_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_release_paint_fn
 * @brief Let go of what the backend keeps to paint @p window (its pixels).
 *
 * Called by ::lh_os_window_on_native_destroy, whoever closed the window, while
 * the window still knows its backend. Optional: a backend that keeps nothing per
 * window for its paint has nothing to release.
 *
 * @param context The backend's context.
 * @param window  The window going away; never ::lh_null.
 */
typedef lh_void(lh_os_window_backend_release_paint_fn)(lh_ptr context, struct lh_os_window *window);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_RELEASE_PAINT_FN_H */
