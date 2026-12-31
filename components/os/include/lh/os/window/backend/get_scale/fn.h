/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_get_scale_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_GET_SCALE_FN_H
#define LH_OS_WINDOW_BACKEND_GET_SCALE_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/float.h>
#include <lh/core/ptr.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_get_scale_fn
 * @brief Read the DPI / backing scale factor of @p window (`1.0f` at 96 DPI / 1x).
 *
 * Optional. Without it ::lh_os_window_get_scale returns `1.0f`.
 *
 * @param context The backend's context.
 * @param window  The window; open.
 * @return Positive scale factor (`>= 1.0f` on standard/HiDPI displays).
 */
typedef lh_float_t(lh_os_window_backend_get_scale_fn)(lh_ptr context,
                                                    const struct lh_os_window *window);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_GET_SCALE_FN_H */
