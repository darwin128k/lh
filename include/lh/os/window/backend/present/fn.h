/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_present_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_PRESENT_FN_H
#define LH_OS_WINDOW_BACKEND_PRESENT_FN_H

#include <lh/core/math/rect.h>
#include <lh/os/window/surface.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_present_fn
 * @brief Put damaged pixels from a surface on the backend's window.
 *
 * The backend performs no scaling or alpha compositing: pixels are already
 * composed and this call only puts bytes on screen. The surface is not copied
 * by the portable layer and is needed only until the call returns.
 *
 * @param native Backend-native window state.
 * @param context Backend context.
 * @param surface Non-owning packed RGBA surface.
 * @param damage Damaged surface/client rectangle, or null/empty for all.
 * @return True when the backend presented the pixels.
 */
typedef lh_bool_t(lh_os_window_backend_present_fn)(lh_ptr native, lh_ptr context,
                                                   const lh_os_window_surface_t *surface,
                                                   const lh_math_rect_t *damage);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_PRESENT_FN_H */
