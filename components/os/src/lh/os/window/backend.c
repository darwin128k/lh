/**
 * @file backend.c
 * @brief Implementation of `lh/os/window/backend.h`.
 */

#include <lh/os/window/backend.h>

#include <lh/core/assert/runtime.h>

lh_os_window_backend_open_fn *
lh_os_window_backend_get_open(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->open;
}

lh_void
lh_os_window_backend_set_open(lh_os_window_backend_t *self, lh_os_window_backend_open_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->open = fn;
}

lh_os_window_backend_close_fn *
lh_os_window_backend_get_close(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->close;
}

lh_void
lh_os_window_backend_set_close(lh_os_window_backend_t *self, lh_os_window_backend_close_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->close = fn;
}

lh_timer_clock_fn *
lh_os_window_backend_get_now(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->now;
}

lh_void
lh_os_window_backend_set_now(lh_os_window_backend_t *self, lh_timer_clock_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->now = fn;
}

lh_os_window_backend_set_timer_fn *
lh_os_window_backend_get_set_timer(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->set_timer;
}

lh_void
lh_os_window_backend_set_set_timer(lh_os_window_backend_t *self,
                                   lh_os_window_backend_set_timer_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->set_timer = fn;
}

lh_os_window_backend_set_enabled_fn *
lh_os_window_backend_get_set_enabled(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->set_enabled;
}

lh_void
lh_os_window_backend_set_set_enabled(lh_os_window_backend_t *self,
                                     lh_os_window_backend_set_enabled_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->set_enabled = fn;
}

lh_os_window_backend_minimize_fn *
lh_os_window_backend_get_minimize(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->minimize;
}

lh_void
lh_os_window_backend_set_minimize(lh_os_window_backend_t *self,
                                  lh_os_window_backend_minimize_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->minimize = fn;
}

lh_os_window_backend_set_maximized_fn *
lh_os_window_backend_get_set_maximized(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->set_maximized;
}

lh_void
lh_os_window_backend_set_set_maximized(lh_os_window_backend_t *self,
                                       lh_os_window_backend_set_maximized_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->set_maximized = fn;
}

lh_os_window_backend_set_corner_radius_fn *
lh_os_window_backend_get_set_corner_radius(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->set_corner_radius;
}

lh_void
lh_os_window_backend_set_set_corner_radius(lh_os_window_backend_t *self,
                                           lh_os_window_backend_set_corner_radius_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->set_corner_radius = fn;
}

lh_os_window_backend_get_client_size_fn *
lh_os_window_backend_get_get_client_size(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->get_client_size;
}

lh_void
lh_os_window_backend_set_get_client_size(lh_os_window_backend_t *self,
                                         lh_os_window_backend_get_client_size_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->get_client_size = fn;
}

lh_os_window_backend_get_position_fn *
lh_os_window_backend_get_get_position(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->get_position;
}

lh_void
lh_os_window_backend_set_get_position(lh_os_window_backend_t *self,
                                      lh_os_window_backend_get_position_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->get_position = fn;
}

lh_os_window_backend_now_us_fn *
lh_os_window_backend_get_now_us(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->now_us;
}

lh_void
lh_os_window_backend_set_now_us(lh_os_window_backend_t *self, lh_os_window_backend_now_us_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->now_us = fn;
}

lh_os_window_backend_present_fn *
lh_os_window_backend_get_present(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->present;
}

lh_void
lh_os_window_backend_set_present(lh_os_window_backend_t *self, lh_os_window_backend_present_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->present = fn;
}

lh_os_window_backend_set_topmost_fn *
lh_os_window_backend_get_set_topmost(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->set_topmost;
}

lh_void
lh_os_window_backend_set_set_topmost(lh_os_window_backend_t *self,
                                     lh_os_window_backend_set_topmost_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->set_topmost = fn;
}

lh_os_window_backend_set_icon_fn *
lh_os_window_backend_get_set_icon(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->set_icon;
}

lh_void
lh_os_window_backend_set_set_icon(lh_os_window_backend_t *self,
                                  lh_os_window_backend_set_icon_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->set_icon = fn;
}

lh_os_window_backend_start_move_fn *
lh_os_window_backend_get_start_move(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->start_move;
}

lh_void
lh_os_window_backend_set_start_move(lh_os_window_backend_t *self,
                                    lh_os_window_backend_start_move_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->start_move = fn;
}

lh_os_window_backend_get_work_area_fn *
lh_os_window_backend_get_get_work_area(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->get_work_area;
}

lh_void
lh_os_window_backend_set_get_work_area(lh_os_window_backend_t *self,
                                       lh_os_window_backend_get_work_area_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->get_work_area = fn;
}

lh_os_window_backend_set_title_fn *
lh_os_window_backend_get_set_title(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->set_title;
}

lh_void
lh_os_window_backend_set_set_title(lh_os_window_backend_t *self,
                                   lh_os_window_backend_set_title_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->set_title = fn;
}

lh_os_window_backend_set_cursor_fn *
lh_os_window_backend_get_set_cursor(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->set_cursor;
}

lh_void
lh_os_window_backend_set_set_cursor(lh_os_window_backend_t *self,
                                    lh_os_window_backend_set_cursor_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->set_cursor = fn;
}

lh_os_window_backend_set_min_size_fn *
lh_os_window_backend_get_set_min_size(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->set_min_size;
}

lh_void
lh_os_window_backend_set_set_min_size(lh_os_window_backend_t *self,
                                      lh_os_window_backend_set_min_size_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->set_min_size = fn;
}

lh_os_window_backend_get_scale_fn *
lh_os_window_backend_get_get_scale(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->get_scale;
}

lh_void
lh_os_window_backend_set_get_scale(lh_os_window_backend_t *self,
                                   lh_os_window_backend_get_scale_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->get_scale = fn;
}

lh_os_window_backend_invalidate_fn *
lh_os_window_backend_get_invalidate(const lh_os_window_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->invalidate;
}

lh_void
lh_os_window_backend_set_invalidate(lh_os_window_backend_t *self,
                                    lh_os_window_backend_invalidate_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->invalidate = fn;
}

lh_void
lh_os_window_backend_present(const lh_os_window_backend_t *self, lh_ptr native, lh_ptr context,
                             const lh_os_window_surface_t *surface, const lh_math_rect_t *damage)
{
    lh_os_window_backend_present_fn *present = lh_os_window_backend_get_present(self);

    if (lh_null_ne(lh_ptr_rcast(lh_void, present)))
    {
        (void)present(native, context, surface, damage);
    }
}

lh_void
lh_os_window_backend_init(lh_os_window_backend_t *self)
{
    lh_os_window_backend_set_open(self, lh_null);
    lh_os_window_backend_set_close(self, lh_null);
    lh_os_window_backend_set_now(self, lh_null);
    lh_os_window_backend_set_set_timer(self, lh_null);
    lh_os_window_backend_set_set_enabled(self, lh_null);
    lh_os_window_backend_set_minimize(self, lh_null);
    lh_os_window_backend_set_set_maximized(self, lh_null);
    lh_os_window_backend_set_set_corner_radius(self, lh_null);
    lh_os_window_backend_set_get_client_size(self, lh_null);
    lh_os_window_backend_set_get_position(self, lh_null);
    lh_os_window_backend_set_now_us(self, lh_null);
    lh_os_window_backend_set_present(self, lh_null);
    lh_os_window_backend_set_set_topmost(self, lh_null);
    lh_os_window_backend_set_set_icon(self, lh_null);
    lh_os_window_backend_set_start_move(self, lh_null);
    lh_os_window_backend_set_get_work_area(self, lh_null);
    lh_os_window_backend_set_set_title(self, lh_null);
    lh_os_window_backend_set_set_cursor(self, lh_null);
    lh_os_window_backend_set_set_min_size(self, lh_null);
    lh_os_window_backend_set_get_scale(self, lh_null);
    lh_os_window_backend_set_invalidate(self, lh_null);
}

lh_bool_t
lh_os_window_backend_is_complete(const lh_os_window_backend_t *self)
{
    return lh_cast_static(
        lh_bool_t, lh_null_ne(lh_ptr_rcast(lh_void, lh_os_window_backend_get_open(self))) &&
                       lh_null_ne(lh_ptr_rcast(lh_void, lh_os_window_backend_get_close(self))) &&
                       lh_null_ne(lh_ptr_rcast(lh_void, lh_os_window_backend_get_now(self))));
}
