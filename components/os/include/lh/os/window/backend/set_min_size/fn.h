/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_set_min_size_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_SET_MIN_SIZE_FN_H
#define LH_OS_WINDOW_BACKEND_SET_MIN_SIZE_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_set_min_size_fn
 * @brief Set the minimum client size of @p window in logical points.
 *
 * Passing `0` for a dimension clears that constraint. Optional. Without it
 * ::lh_os_window_set_min_size does nothing.
 *
 * @param context    The backend's context.
 * @param window     The window; open.
 * @param min_width  Minimum client width (`>= 0`).
 * @param min_height Minimum client height (`>= 0`).
 */
typedef lh_void(lh_os_window_backend_set_min_size_fn)(lh_ptr context, struct lh_os_window *window,
                                                      int min_width, int min_height);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_SET_MIN_SIZE_FN_H */
