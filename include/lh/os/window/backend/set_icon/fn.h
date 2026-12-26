/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_set_icon_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_SET_ICON_FN_H
#define LH_OS_WINDOW_BACKEND_SET_ICON_FN_H

#include <lh/os/window/surface.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_set_icon_fn
 * @brief Give @p window the picture the system shows for it.
 *
 * Optional. Without it ::lh_os_window_set_icon does nothing, and the window has the
 * icon the system gives a program that names none. The pixels are needed only until
 * the call returns; the backend makes the sizes the system asks for out of them.
 *
 * @param context The backend's context.
 * @param window  The window; open.
 * @param icon    Non-owning packed RGBA pixels; valid and not empty.
 */
typedef lh_void(lh_os_window_backend_set_icon_fn)(lh_ptr context, struct lh_os_window *window,
                                                  const lh_os_window_surface_t *icon);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_SET_ICON_FN_H */
