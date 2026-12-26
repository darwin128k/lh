/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_get_work_area_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_GET_WORK_AREA_FN_H
#define LH_OS_WINDOW_BACKEND_GET_WORK_AREA_FN_H

#include <lh/core/math/rect.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_get_work_area_fn
 * @brief Read the part of the main screen that is left for windows.
 *
 * Optional. Without it ::lh_os_app_try_get_work_area answers false. Asked before any
 * window is open, so it is about the backend and takes no window.
 *
 * @param context The backend's context.
 * @param area    Receives the area in screen coordinates; never ::lh_null, and
 *                untouched on failure.
 * @return True when the area was read.
 */
typedef lh_bool_t(lh_os_window_backend_get_work_area_fn)(lh_ptr context, lh_math_rect_t *area);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_GET_WORK_AREA_FN_H */
