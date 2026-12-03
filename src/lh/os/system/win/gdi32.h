/**
 * @file gdi32.h
 * @brief Backend-private: the part of gdi32.dll the window uses -- the region a
 *        window is cut to -- declared by us instead of `<windows.h>`.
 *
 * Same rules as user32.h. Everything here exists since Windows 95 / NT 3.1.
 */

#ifndef LH_SRC_OS_SYSTEM_WIN_GDI32_H
#define LH_SRC_OS_SYSTEM_WIN_GDI32_H

#include <lh/os/system/win/user32.h>

/** A region of a rounded rectangle, the corner ellipses being `width` by `height`.
   Passed to ::SetWindowRgn to round a window's corners. Present since Windows 95. */
LH_OS_SYSTEM_WIN_IMPORT lh_os_system_win_handle_t LH_OS_SYSTEM_WIN_CALL
CreateRoundRectRgn(lh_int_t left, lh_int_t top, lh_int_t right, lh_int_t bottom, lh_int_t width,
                   lh_int_t height);

#endif /* LH_SRC_OS_SYSTEM_WIN_GDI32_H */
