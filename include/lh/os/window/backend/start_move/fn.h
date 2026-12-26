/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_start_move_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_START_MOVE_FN_H
#define LH_OS_WINDOW_BACKEND_START_MOVE_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_start_move_fn
 * @brief Let the system move @p window with the pointer that is down on it.
 *
 * Optional. Without it ::lh_os_window_start_move does nothing. The system owns the
 * pointer from here on: the press the application was told of ends with
 * ::lh_input_kind_pointer_cancel, not with a release. The call may last as long as
 * the move does; the window's timer keeps running through it.
 *
 * @param context The backend's context.
 * @param window  The window; open.
 */
typedef lh_void(lh_os_window_backend_start_move_fn)(lh_ptr context, struct lh_os_window *window);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_START_MOVE_FN_H */
