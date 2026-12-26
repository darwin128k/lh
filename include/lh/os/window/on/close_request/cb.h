/**
 * @file cb.h
 * @brief Pointer to ::lh_os_window_on_close_request_fn.
 */

#ifndef LH_OS_WINDOW_ON_CLOSE_REQUEST_CB_H
#define LH_OS_WINDOW_ON_CLOSE_REQUEST_CB_H

#include <lh/os/window/on/close_request/fn.h>
#include <lh/core/util/ptr.h>

/**
 * @def lh_os_window_on_close_request_cb
 * @brief Pointer to ::lh_os_window_on_close_request_fn.
 */
#define lh_os_window_on_close_request_cb lh_ptr_of(lh_os_window_on_close_request_fn)

#endif /* LH_OS_WINDOW_ON_CLOSE_REQUEST_CB_H */
