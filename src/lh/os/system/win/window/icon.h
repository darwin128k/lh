/**
 * @file icon.h
 * @brief Backend-private: a Windows icon out of straight-alpha pixels.
 */

#ifndef LH_SRC_OS_SYSTEM_WIN_WINDOW_ICON_H
#define LH_SRC_OS_SYSTEM_WIN_WINDOW_ICON_H

#include <lh/os/system/win/gdi32.h>
#include <lh/os/window/surface.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Make an icon of @p size x @p size pixels out of @p surface, scaled to it.
 *
 * @param surface The picture; valid (::lh_os_window_surface_is_valid).
 * @param size    Side of the icon in pixels; more than zero.
 * @return The icon, ended with ::DestroyIcon, or null.
 */
lh_os_system_win_handle_t
lh_os_system_win_icon_create(const lh_os_window_surface_t *surface, int size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_WIN_WINDOW_ICON_H */
