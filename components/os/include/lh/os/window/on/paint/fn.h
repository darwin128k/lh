/**
 * @file fn.h
 * @brief Paint notify function type for ::lh_os_window_t.
 *
 * Not a pointer type by itself. ::lh_os_window_on_paint_cb is the pointer.
 */

#ifndef LH_OS_WINDOW_ON_PAINT_FN_H
#define LH_OS_WINDOW_ON_PAINT_FN_H

#include <lh/core/ptr.h>

struct lh_os_window;

/**
 * @typedef lh_os_window_on_paint_fn
 * @brief Called when the window system asks @p self to repaint its client area.
 */
typedef lh_void(lh_os_window_on_paint_fn)(struct lh_os_window *self, lh_ptr context);

#endif /* LH_OS_WINDOW_ON_PAINT_FN_H */
