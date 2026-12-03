/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_end_paint_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_END_PAINT_FN_H
#define LH_OS_WINDOW_BACKEND_END_PAINT_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_end_paint_fn
 * @brief Show what the application drew into the pixels of @p window.
 *
 * Called by ::lh_os_window_on_native_paint after the application's paint, when
 * the backend's `begin_paint` handed out the pixels: the backend puts the
 * rectangle asked for on the screen -- copies it into the system window, or marks
 * it for the window it is drawn inside. Optional: without it nothing is shown
 * that the backend does not show by itself.
 *
 * @param context The backend's context.
 * @param window  The window being painted; never ::lh_null.
 * @param target  The paint target ::lh_os_window_on_native_paint was given.
 * @param left    Left edge of the rectangle asked for.
 * @param top     Top edge of it.
 * @param right   Right edge of it, exclusive.
 * @param bottom  Bottom edge of it, exclusive.
 */
typedef lh_void(lh_os_window_backend_end_paint_fn)(lh_ptr context, struct lh_os_window *window,
                                                   lh_ptr target, int left, int top, int right,
                                                   int bottom);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_END_PAINT_FN_H */
