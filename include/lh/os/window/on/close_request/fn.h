/**
 * @file fn.h
 * @brief Close query function type for ::lh_os_window_t.
 *
 * Not a pointer type by itself. ::lh_os_window_on_close_request_cb is the pointer.
 */

#ifndef LH_OS_WINDOW_ON_CLOSE_REQUEST_FN_H
#define LH_OS_WINDOW_ON_CLOSE_REQUEST_FN_H

#include <lh/core/bool.h>
#include <lh/core/ptr.h>

struct lh_os_window;

/**
 * @typedef lh_os_window_on_close_request_fn
 * @brief Answer whether the window may close now.
 *
 * Asked when the user closes the window (caption close, Alt+F4, the task bar) and
 * before anything is torn down. ::lh_bool_true lets it close, and
 * ::lh_os_window_on_close_fn follows. ::lh_bool_false keeps it open: the application
 * finishes what it has to and calls ::lh_os_window_close itself, or asks the user.
 */
typedef lh_bool_t(lh_os_window_on_close_request_fn)(struct lh_os_window *self, lh_ptr context);

#endif /* LH_OS_WINDOW_ON_CLOSE_REQUEST_FN_H */
