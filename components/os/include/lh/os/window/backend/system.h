/**
 * @file system.h
 * @brief The system backend of a window: ::lh_os_window_backend_t over
 *        `lh/os/system/window.h`.
 *
 * One table for every operating system LH has a window system for — Win32, X11
 * and AppKit. The link picks which `lh_os_system_window_*` exist; the calls here
 * are portable and only translate the contract into them. The backend's state
 * per window (::lh_os_window_get_native) is the system's handle itself.
 *
 * The table is the host's, filled by ::lh_os_window_backend_system_init, and
 * installed on an application with ::lh_os_app_install_window_backend; nothing
 * installs it by default. The context is not used.
 *
 * Requires ::LH_LIBRARY_OPTION_OS_WINDOW: it is the one part of the window that
 * needs an operating system.
 */

#ifndef LH_OS_WINDOW_BACKEND_SYSTEM_H
#define LH_OS_WINDOW_BACKEND_SYSTEM_H

#include <lh/config/require.h>
#include <lh/os/system/window/handle.h>
#include <lh/os/window.h>

lh_config_require(LH_LIBRARY_OPTION_OS_WINDOW, "lh/os/window/backend/system.h");

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The system's handle of @p window, or ::LH_OS_SYSTEM_WINDOW_HANDLE_INVALID
 *        when it is not open.
 *
 * For code that talks to the system around the window — anything that
 * needs the `HWND` — and only for a window opened on this backend.
 *
 * @param window The window; must not be null.
 * @return The handle.
 */
lh_os_system_window_handle_t
lh_os_window_backend_system_get_handle(const lh_os_window_t *window);

/** @brief `now`: ::lh_os_tick_ms. */
lh_tick_t
lh_os_window_backend_system_now(lh_ptr context);

/** @brief `now_us`: ::lh_os_tick_us. */
lh_u64_t
lh_os_window_backend_system_now_us(lh_ptr context);

/** @brief `open`: ::lh_os_system_window_open with the window's frame, corner and
 *         placement, the handle stored as the window's native state. */
lh_bool_t
lh_os_window_backend_system_open(lh_ptr context, lh_os_window_t *window, const lh_char_t *title,
                                 int width, int height, lh_os_window_t *owner);

/** @brief `close`: ::lh_os_system_window_close. */
lh_void
lh_os_window_backend_system_close(lh_ptr context, lh_os_window_t *window);

/** @brief `set_timer`: ::lh_os_system_window_set_timer. */
lh_void
lh_os_window_backend_system_set_timer(lh_ptr context, lh_os_window_t *window, lh_u32_t ms);

/** @brief `set_enabled`: ::lh_os_system_window_set_enabled. */
lh_void
lh_os_window_backend_system_set_enabled(lh_ptr context, lh_os_window_t *window, lh_bool_t enabled);

/** @brief `minimize`: ::lh_os_system_window_minimize. */
lh_void
lh_os_window_backend_system_minimize(lh_ptr context, lh_os_window_t *window);

/** @brief `set_maximized`: ::lh_os_system_window_set_maximized. */
lh_void
lh_os_window_backend_system_set_maximized(lh_ptr context, lh_os_window_t *window,
                                          lh_bool_t maximized);

/** @brief `set_corner_radius`: ::lh_os_system_window_set_corner_radius. */
lh_void
lh_os_window_backend_system_set_corner_radius(lh_ptr context, lh_os_window_t *window, int radius);

/** @brief `get_client_size`: ::lh_os_system_window_get_client_size. */
lh_bool_t
lh_os_window_backend_system_get_client_size(lh_ptr context, const lh_os_window_t *window,
                                            int *width, int *height);

/** @brief `get_position`: ::lh_os_system_window_get_position. */
lh_bool_t
lh_os_window_backend_system_get_position(lh_ptr context, const lh_os_window_t *window, int *x,
                                         int *y);

/**
 * @brief Present a surface through the Win32 system backend synchronously.
 * @param native The native window state.
 * @param context Unused backend context.
 * @param surface The non-owning packed pixel surface.
 * @param damage The damaged area, or null/empty for the whole surface.
 * @return True when GDI presented the pixels.
 */
#if defined(_WIN32)
lh_bool_t
lh_os_window_backend_system_present(lh_ptr native, lh_ptr context,
                                    const lh_os_window_surface_t *surface,
                                    const lh_math_rect_t *damage);
#endif

/** @brief `set_topmost`: ::lh_os_system_window_set_topmost. */
lh_void
lh_os_window_backend_system_set_topmost(lh_ptr context, lh_os_window_t *window, lh_bool_t topmost);

/** @brief `set_icon`: ::lh_os_system_window_set_icon. */
lh_void
lh_os_window_backend_system_set_icon(lh_ptr context, lh_os_window_t *window,
                                     const lh_os_window_surface_t *icon);

/** @brief `start_move`: ::lh_os_system_window_start_move. */
lh_void
lh_os_window_backend_system_start_move(lh_ptr context, lh_os_window_t *window);

/** @brief `get_work_area`: ::lh_os_system_window_get_work_area. */
lh_bool_t
lh_os_window_backend_system_get_work_area(lh_ptr context, lh_math_rect_t *area);

/** @brief `set_title`: ::lh_os_system_window_set_title. */
lh_void
lh_os_window_backend_system_set_title(lh_ptr context, lh_os_window_t *window,
                                      const lh_char_t *title);

/** @brief `set_cursor`: ::lh_os_system_window_set_cursor. */
lh_void
lh_os_window_backend_system_set_cursor(lh_ptr context, lh_os_window_t *window,
                                       lh_os_window_cursor_t cursor);

/** @brief `set_min_size`: ::lh_os_system_window_set_min_size. */
lh_void
lh_os_window_backend_system_set_min_size(lh_ptr context, lh_os_window_t *window, int min_width,
                                         int min_height);

/** @brief `get_scale`: ::lh_os_system_window_get_scale. */
lh_float_t
lh_os_window_backend_system_get_scale(lh_ptr context, const lh_os_window_t *window);

/** @brief `invalidate`: ::lh_os_system_window_invalidate. */
lh_void
lh_os_window_backend_system_invalidate(lh_ptr context, lh_os_window_t *window);

/**
 * @brief Fill @p table with every slot of the system backend.
 *
 * @param table The host's table; must not be null, and must outlive every
 *              window opened on it.
 */
lh_void
lh_os_window_backend_system_init(lh_os_window_backend_t *table);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_WINDOW_BACKEND_SYSTEM_H */
