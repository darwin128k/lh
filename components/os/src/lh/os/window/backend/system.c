/**
 * @file system.c
 * @brief Implementation of `lh/os/window/backend/system.h`.
 */

#include <lh/os/window/backend/system.h>

#include <lh/core/attribute/unused.h>
#include <lh/core/util/return.h>
#include <lh/os/system/window.h>
#include <lh/os/tick.h>

#if defined(_WIN32)
lh_bool_t
lh_os_system_win_window_present(lh_ptr native, const lh_os_window_surface_t *surface,
                                const lh_math_rect_t *damage);
#elif defined(__APPLE__)
lh_bool_t
lh_os_system_apple_window_present(lh_ptr native, const lh_os_window_surface_t *surface,
                                  const lh_math_rect_t *damage);
#elif defined(__unix__)
lh_bool_t
lh_os_system_posix_window_present(lh_ptr native, const lh_os_window_surface_t *surface,
                                  const lh_math_rect_t *damage);
#endif

lh_os_system_window_handle_t
lh_os_window_backend_system_get_handle(const lh_os_window_t *window)
{
    return lh_os_window_get_native(window);
}

lh_tick_t
lh_os_window_backend_system_now(lh_ptr context)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_tick_ms();
}

lh_u64_t
lh_os_window_backend_system_now_us(lh_ptr context)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_tick_us();
}

lh_bool_t
lh_os_window_backend_system_open(lh_ptr context, lh_os_window_t *window, const lh_char_t *title,
                                 int width, int height, lh_os_window_t *owner)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_handle_t owner_handle = LH_OS_SYSTEM_WINDOW_HANDLE_INVALID;

    if (lh_null_ne(owner))
    {
        owner_handle = lh_os_window_backend_system_get_handle(owner);
    }
    /* Win32 and X11 store the handle on the window while it is being created, because
       their first messages already need it; AppKit stores it here. Either way it is the
       window's native state once this returns. */
    lh_os_system_window_handle_t handle = lh_os_system_window_open(
        title, width, height, window, owner_handle, lh_os_window_get_frame(window),
        lh_os_window_get_corner(window), lh_os_window_is_translucent(window),
        lh_os_window_get_placement(window));

    lh_return_if(!lh_os_system_window_is_valid(handle), lh_bool_false);
    lh_os_window_set_native(window, handle);
    return lh_bool_true;
}

lh_void
lh_os_window_backend_system_close(lh_ptr context, lh_os_window_t *window)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_close(lh_os_window_backend_system_get_handle(window));
}

lh_void
lh_os_window_backend_system_set_timer(lh_ptr context, lh_os_window_t *window, lh_u32_t ms)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_set_timer(lh_os_window_backend_system_get_handle(window), ms);
}

lh_void
lh_os_window_backend_system_set_enabled(lh_ptr context, lh_os_window_t *window, lh_bool_t enabled)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_set_enabled(lh_os_window_backend_system_get_handle(window), enabled);
}

lh_void
lh_os_window_backend_system_minimize(lh_ptr context, lh_os_window_t *window)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_minimize(lh_os_window_backend_system_get_handle(window));
}

lh_void
lh_os_window_backend_system_set_maximized(lh_ptr context, lh_os_window_t *window,
                                          lh_bool_t maximized)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_set_maximized(lh_os_window_backend_system_get_handle(window), maximized);
}

lh_void
lh_os_window_backend_system_set_corner_radius(lh_ptr context, lh_os_window_t *window, int radius)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_set_corner_radius(lh_os_window_backend_system_get_handle(window), radius);
}

lh_bool_t
lh_os_window_backend_system_get_client_size(lh_ptr context, const lh_os_window_t *window,
                                            int *width, int *height)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_system_window_get_client_size(lh_os_window_backend_system_get_handle(window),
                                               width, height);
}

lh_bool_t
lh_os_window_backend_system_get_position(lh_ptr context, const lh_os_window_t *window, int *x,
                                         int *y)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_system_window_get_position(lh_os_window_backend_system_get_handle(window), x, y);
}

lh_void
lh_os_window_backend_system_set_topmost(lh_ptr context, lh_os_window_t *window, lh_bool_t topmost)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_set_topmost(lh_os_window_backend_system_get_handle(window), topmost);
}

lh_void
lh_os_window_backend_system_set_icon(lh_ptr context, lh_os_window_t *window,
                                     const lh_os_window_surface_t *icon)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_set_icon(lh_os_window_backend_system_get_handle(window), icon);
}

lh_void
lh_os_window_backend_system_start_move(lh_ptr context, lh_os_window_t *window)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_start_move(lh_os_window_backend_system_get_handle(window));
}

lh_bool_t
lh_os_window_backend_system_get_work_area(lh_ptr context, lh_math_rect_t *area)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_system_window_get_work_area(area);
}

lh_void
lh_os_window_backend_system_set_title(lh_ptr context, lh_os_window_t *window,
                                      const lh_char_t *title)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_set_title(lh_os_window_backend_system_get_handle(window), title);
}

lh_void
lh_os_window_backend_system_set_cursor(lh_ptr context, lh_os_window_t *window,
                                       lh_os_window_cursor_t cursor)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_set_cursor(lh_os_window_backend_system_get_handle(window), cursor);
}

lh_void
lh_os_window_backend_system_set_min_size(lh_ptr context, lh_os_window_t *window, int min_width,
                                         int min_height)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_set_min_size(lh_os_window_backend_system_get_handle(window), min_width,
                                     min_height);
}

lh_float_t
lh_os_window_backend_system_get_scale(lh_ptr context, const lh_os_window_t *window)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_system_window_get_scale(lh_os_window_backend_system_get_handle(window));
}

lh_void
lh_os_window_backend_system_invalidate(lh_ptr context, lh_os_window_t *window)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_os_system_window_invalidate(lh_os_window_backend_system_get_handle(window));
}

#if defined(_WIN32) || defined(__APPLE__) || defined(__unix__)
lh_bool_t
lh_os_window_backend_system_present(lh_ptr native, lh_ptr context,
                                    const lh_os_window_surface_t *surface,
                                    const lh_math_rect_t *damage)
{
    LH_ATTRIBUTE_UNUSED(context);
#    if defined(_WIN32)
    return lh_os_system_win_window_present(native, surface, damage);
#    elif defined(__APPLE__)
    return lh_os_system_apple_window_present(native, surface, damage);
#    else
    return lh_os_system_posix_window_present(native, surface, damage);
#    endif
}
#endif

lh_void
lh_os_window_backend_system_init(lh_os_window_backend_t *table)
{
    lh_os_window_backend_init(table);
    lh_os_window_backend_set_open(table, lh_os_window_backend_system_open);
    lh_os_window_backend_set_close(table, lh_os_window_backend_system_close);
    lh_os_window_backend_set_now(table, lh_os_window_backend_system_now);
    lh_os_window_backend_set_set_timer(table, lh_os_window_backend_system_set_timer);
    lh_os_window_backend_set_set_enabled(table, lh_os_window_backend_system_set_enabled);
    lh_os_window_backend_set_minimize(table, lh_os_window_backend_system_minimize);
    lh_os_window_backend_set_set_maximized(table, lh_os_window_backend_system_set_maximized);
    lh_os_window_backend_set_set_corner_radius(table,
                                               lh_os_window_backend_system_set_corner_radius);
    lh_os_window_backend_set_get_client_size(table, lh_os_window_backend_system_get_client_size);
    lh_os_window_backend_set_get_position(table, lh_os_window_backend_system_get_position);
    lh_os_window_backend_set_now_us(table, lh_os_window_backend_system_now_us);
    lh_os_window_backend_set_set_topmost(table, lh_os_window_backend_system_set_topmost);
    lh_os_window_backend_set_set_icon(table, lh_os_window_backend_system_set_icon);
    lh_os_window_backend_set_start_move(table, lh_os_window_backend_system_start_move);
    lh_os_window_backend_set_get_work_area(table, lh_os_window_backend_system_get_work_area);
    lh_os_window_backend_set_set_title(table, lh_os_window_backend_system_set_title);
    lh_os_window_backend_set_set_cursor(table, lh_os_window_backend_system_set_cursor);
    lh_os_window_backend_set_set_min_size(table, lh_os_window_backend_system_set_min_size);
    lh_os_window_backend_set_get_scale(table, lh_os_window_backend_system_get_scale);
    lh_os_window_backend_set_invalidate(table, lh_os_window_backend_system_invalidate);
#if defined(_WIN32) || defined(__APPLE__) || defined(__unix__)
    lh_os_window_backend_set_present(table, lh_os_window_backend_system_present);
#endif
}
