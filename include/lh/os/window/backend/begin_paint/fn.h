/**
 * @file fn.h
 * @brief Function type ::lh_os_window_backend_begin_paint_fn.
 */

#ifndef LH_OS_WINDOW_BACKEND_BEGIN_PAINT_FN_H
#define LH_OS_WINDOW_BACKEND_BEGIN_PAINT_FN_H

#include <lh/core/pixel/buffer.h>
#include <lh/core/ptr.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_window_backend_begin_paint_fn
 * @brief Hand @p window the pixels of its client area for the paint that starts.
 *
 * Called by ::lh_os_window_on_native_paint before the application's paint. The
 * backend fills @p pixels with a view of the client area -- top-down rows of
 * `0xAARRGGBB`, as wide and as high as the client -- that it keeps from one paint
 * to the next, so what the application drew last time is still there and only
 * what changed needs drawing again; after a resize the pixels are new and their
 * content undefined. The application reads them through
 * ::lh_os_window_get_paint_pixels, whatever the backend: a system window, a window
 * drawn inside another, a board's panel.
 *
 * Optional: without it, or when it returns false, the paint goes on with the
 * target alone (::lh_os_window_get_paint_target) and the pixels stay empty.
 *
 * @param context The backend's context.
 * @param window  The window being painted; never ::lh_null.
 * @param target  The paint target ::lh_os_window_on_native_paint was given.
 * @param left    Left edge of the rectangle asked for.
 * @param top     Top edge of it.
 * @param right   Right edge of it, exclusive.
 * @param bottom  Bottom edge of it, exclusive.
 * @param pixels  Receives the view; never ::lh_null.
 * @return True when @p pixels holds the client area.
 */
typedef lh_bool_t(lh_os_window_backend_begin_paint_fn)(lh_ptr context, struct lh_os_window *window,
                                                       lh_ptr target, int left, int top, int right,
                                                       int bottom, lh_pixel_buffer_t *pixels);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_BEGIN_PAINT_FN_H */
