/**
 * @file window.h
 * @brief Platform window primitives behind ::lh_os_window_t.
 *
 * Win32 lives in `src/lh/os/system/win/window.c`, X11 in
 * `src/lh/os/system/posix/window.c`, AppKit in `src/lh/os/system/apple/window.m`.
 *
 * Requires ::LH_LIBRARY_OPTION_OS_WINDOW.
 */

#ifndef LH_OS_SYSTEM_WINDOW_H
#define LH_OS_SYSTEM_WINDOW_H

#include <lh/config/require.h>
#include <lh/os/system/window/handle.h>
#include <lh/os/window/frame.h>
#include <lh/os/window/placement.h>
#include <lh/os/window/surface.h>
#include <lh/core/math/rect.h>
#include <lh/core/numeric/float.h>
#include <lh/core/timer/tick.h>
#include <lh/os/window/cursor.h>

lh_config_require(LH_LIBRARY_OPTION_OS_WINDOW, "lh/os/system/window.h");

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Create and show a window.
 *
 * @p user is an ::lh_os_window_t * stored on the native window.
 * @p owner is the owner/parent handle for a modal child, or invalid for
 * top-level.
 * @p frame says whose frame the window has; ::lh_os_window_frame_own creates it with
 * no OS frame, so the client is the whole window and @p width x @p height is the
 * client size. @p corner (> `0`) cuts the window to a rounded region of that radius.
 * @p translucent makes the alpha of its pixels decide what is seen of the desktop behind
 * it, and its shape; read only with a frame of its own, and @p corner is not cut then.
 * @p placement says where it opens; ::lh_os_window_placement_center puts it in the
 * middle of the work area of the monitor it opens on.
 */
lh_os_system_window_handle_t
lh_os_system_window_open(const lh_char_t *title, int width, int height, lh_ptr user,
                         lh_os_system_window_handle_t owner, lh_os_window_frame_t frame, int corner,
                         lh_bool_t translucent, lh_os_window_placement_t placement);

/**
 * @brief Re-cut @p handle's corners, or make them square again at `0`.
 *
 * A no-op when invalid.
 */
lh_void
lh_os_system_window_set_corner_radius(lh_os_system_window_handle_t handle, int radius);

/**
 * @brief Send @p handle to the taskbar minimized, or put it back.
 *
 * A no-op when invalid.
 */
lh_void
lh_os_system_window_minimize(lh_os_system_window_handle_t handle);

/**
 * @brief Fill the screen with @p handle, or put it back the way it was.
 *
 * A no-op when invalid.
 */
lh_void
lh_os_system_window_set_maximized(lh_os_system_window_handle_t handle, lh_bool_t maximized);

/**
 * @brief True when @p handle names a live window.
 */
lh_bool_t
lh_os_system_window_is_valid(lh_os_system_window_handle_t handle);

/**
 * @brief Enable or disable @p handle (modal parent disable).
 */
lh_void
lh_os_system_window_set_enabled(lh_os_system_window_handle_t handle, lh_bool_t enabled);

/**
 * @brief Destroy @p handle. No-op when invalid.
 */
lh_void
lh_os_system_window_close(lh_os_system_window_handle_t handle);

LH_COMPILER_EXTERN_C_END

/**
 * @enum lh_os_system_window_pump_result
 * @brief Outcome of ::lh_os_system_window_pump_wait.
 */
typedef enum lh_os_system_window_pump_result
{
    lh_os_system_window_pump_quit = 0,
    lh_os_system_window_pump_message = 1,
    lh_os_system_window_pump_timeout = 2
} lh_os_system_window_pump_result_t; /**< Outcome of ::lh_os_system_window_pump_wait. */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Wait up to @p timeout_ms for input, then dispatch pending messages.
 *
 * @p timeout_ms of ::LH_TICK_T_MAX waits forever. Returns
 * ::lh_os_system_window_pump_quit when a quit was posted.
 */
lh_os_system_window_pump_result_t
lh_os_system_window_pump_wait(lh_tick_t timeout_ms);

/**
 * @brief Wake a blocking pump with a quit message.
 */
lh_void
lh_os_system_window_post_quit(void);

/**
 * @brief Ask the window system to call back every @p ms, or stop with `0`.
 *
 * The primitive behind ::lh_os_window_set_on_tick. A window has nothing of its own that
 * comes back on a schedule, so work that repeats can only either spin or stall. This is the "come
 * back later" that neither of those has.
 *
 * @p ms of `0` stops the timer. A period the window system cannot reach is raised to the
 * nearest it can rather than refused.
 */
lh_void
lh_os_system_window_set_timer(lh_os_system_window_handle_t handle, lh_u32_t ms);

/**
 * @brief Client size of @p handle into @p width and @p height.
 *
 * @return True when the size was read.
 */
lh_bool_t
lh_os_system_window_get_client_size(lh_os_system_window_handle_t handle, int *width, int *height);

/**
 * @brief Where @p handle is on the screen, into @p x and @p y (top-left corner,
 *        screen coordinates).
 *
 * @return True when the position was read.
 */
lh_bool_t
lh_os_system_window_get_position(lh_os_system_window_handle_t handle, int *x, int *y);

/**
 * @brief Keep @p handle above the windows of other programs, or put it back among them.
 *
 * A no-op when invalid.
 */
lh_void
lh_os_system_window_set_topmost(lh_os_system_window_handle_t handle, lh_bool_t topmost);

/**
 * @brief Give @p handle its picture, scaled to the sizes the system asks for.
 *
 * AppKit has one picture for the whole application and not one per window: there it is
 * the application's. A no-op when invalid.
 */
lh_void
lh_os_system_window_set_icon(lh_os_system_window_handle_t handle,
                             const lh_os_window_surface_t *icon);

/**
 * @brief Let the system move @p handle with the pointer that is down on it.
 *
 * A no-op when invalid.
 */
lh_void
lh_os_system_window_start_move(lh_os_system_window_handle_t handle);

/**
 * @brief The part of the main screen left for windows, into @p area (screen
 *        coordinates, top-left origin).
 *
 * @return True when the area was read; @p area is untouched otherwise.
 */
lh_bool_t
lh_os_system_window_get_work_area(lh_math_rect_t *area);

/**
 * @brief Update the title bar text of @p handle to @p title (UTF-8).
 *
 * A no-op when invalid.
 */
lh_void
lh_os_system_window_set_title(lh_os_system_window_handle_t handle, const lh_char_t *title);

/**
 * @brief Set the pointer cursor shape over @p handle's client area.
 *
 * A no-op when invalid.
 */
lh_void
lh_os_system_window_set_cursor(lh_os_system_window_handle_t handle, lh_os_window_cursor_t cursor);

/**
 * @brief Set the minimum client size of @p handle in logical points.
 *
 * Passing `0` for a dimension clears that constraint. A no-op when invalid.
 */
lh_void
lh_os_system_window_set_min_size(lh_os_system_window_handle_t handle, int min_width,
                                 int min_height);

/**
 * @brief Read the DPI / backing scale factor of @p handle (`1.0f` when invalid).
 */
lh_float_t
lh_os_system_window_get_scale(lh_os_system_window_handle_t handle);

/**
 * @brief Request a repaint for @p handle on the next message-loop pass.
 *
 * A no-op when invalid.
 */
lh_void
lh_os_system_window_invalidate(lh_os_system_window_handle_t handle);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_SYSTEM_WINDOW_H */
