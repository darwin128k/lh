/**
 * @file shape.h
 * @brief Backend-private: XRectangle rows for the pixels of a surface that are not
 *        transparent.
 *
 * Pure fills of ::lh_os_system_posix_xrectangle_t — no Display. Testable without a
 * server, like corner.h beside it.
 */

#ifndef LH_SRC_OS_SYSTEM_POSIX_WINDOW_SHAPE_H
#define LH_SRC_OS_SYSTEM_POSIX_WINDOW_SHAPE_H

#include <lh/os/system/posix/x11.h>
#include <lh/os/window/surface.h>

/** More rectangles than this are not sent: a request of SHAPE holds no more of them than
   some 32 thousand on a server without BIG-REQUESTS. */
#define LH_OS_SYSTEM_POSIX_SHAPE_MAX 30000U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The runs of pixels of @p surface whose alpha is not zero, as rectangles.
 *
 * One rectangle per run of a row; rows of one run, the same as the row above, share a
 * rectangle with it.
 *
 * @param rows     Receives the first @p capacity of them; null when @p capacity is `0`.
 * @param capacity How many @p rows holds.
 * @param surface  The surface; valid (::lh_os_window_surface_is_valid).
 * @return How many there are, whatever @p capacity is.
 */
lh_usize_t
lh_os_system_posix_shape_rows(lh_os_system_posix_xrectangle_t *rows, lh_usize_t capacity,
                              const lh_os_window_surface_t *surface);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_POSIX_WINDOW_SHAPE_H */
