/**
 * @file group.c
 * @brief An OS-free container that routes input and paints ::lh_ui_widget_t items.
 */

#include <lh/ui/group.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_math_rect_t *
lh_ui_group_get_rect(const lh_ui_group_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_void
lh_ui_group_set_rect(lh_ui_group_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(rect);
    self->rect = *rect;
}

const lh_ui_widget_t *
lh_ui_group_get_widgets(const lh_ui_group_t *self)
{
    lh_assert_runtime_ref(self);
    return self->widgets;
}

lh_ui_widget_t *
lh_ui_group_get_widgets_mut(lh_ui_group_t *self)
{
    lh_assert_runtime_ref(self);
    return self->widgets;
}

lh_void
lh_ui_group_set_widgets(lh_ui_group_t *self, lh_ui_widget_t *widgets)
{
    lh_assert_runtime_ref(self);
    self->widgets = widgets;
}

lh_usize_t
lh_ui_group_get_count(const lh_ui_group_t *self)
{
    lh_assert_runtime_ref(self);
    return self->count;
}

lh_void
lh_ui_group_set_count(lh_ui_group_t *self, lh_usize_t count)
{
    lh_assert_runtime_ref(self);
    self->count = count;
}

lh_sindex_t
lh_ui_group_get_active(const lh_ui_group_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_group_set_active(lh_ui_group_t *self, lh_sindex_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

const lh_ui_layout_t *
lh_ui_group_get_layout(const lh_ui_group_t *self)
{
    lh_assert_runtime_ref(self);
    return self->layout;
}

lh_void
lh_ui_group_set_layout_ref(lh_ui_group_t *self, const lh_ui_layout_t *layout)
{
    lh_assert_runtime_ref(self);
    self->layout = layout;
}

const lh_ui_grid_t *
lh_ui_group_get_grid(const lh_ui_group_t *self)
{
    lh_assert_runtime_ref(self);
    return self->grid;
}

lh_void
lh_ui_group_set_grid_ref(lh_ui_group_t *self, const lh_ui_grid_t *grid)
{
    lh_assert_runtime_ref(self);
    self->grid = grid;
}

const lh_ui_wrap_t *
lh_ui_group_get_wrap(const lh_ui_group_t *self)
{
    lh_assert_runtime_ref(self);
    return self->wrap;
}

lh_void
lh_ui_group_set_wrap_ref(lh_ui_group_t *self, const lh_ui_wrap_t *wrap)
{
    lh_assert_runtime_ref(self);
    self->wrap = wrap;
}

lh_void
lh_ui_group_set_layout(lh_ui_group_t *self, const lh_ui_layout_t *layout)
{
    lh_ui_group_set_layout_ref(self, layout);
    lh_ui_group_set_grid_ref(self, lh_null);
    lh_ui_group_set_wrap_ref(self, lh_null);
}

lh_void
lh_ui_group_set_grid(lh_ui_group_t *self, const lh_ui_grid_t *grid)
{
    lh_ui_group_set_grid_ref(self, grid);
    lh_ui_group_set_layout_ref(self, lh_null);
    lh_ui_group_set_wrap_ref(self, lh_null);
}

lh_void
lh_ui_group_set_wrap(lh_ui_group_t *self, const lh_ui_wrap_t *wrap)
{
    lh_ui_group_set_wrap_ref(self, wrap);
    lh_ui_group_set_layout_ref(self, lh_null);
    lh_ui_group_set_grid_ref(self, lh_null);
}

lh_void
lh_ui_group_init(lh_ui_group_t *self, lh_ui_widget_t *widgets, lh_usize_t count)
{
    lh_ui_group_set_widgets(self, widgets);
    lh_ui_group_set_count(self, count);
    lh_ui_group_set_active(self, -1);
    lh_ui_group_set_layout(self, lh_null);

    lh_math_rect_t bounds;
    lh_math_rect_init_empty(lh_addr_of(bounds));
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        const lh_math_rect_t *child_rect = lh_ui_widget_get_rect(widgets + i);
        if (i == 0U)
        {
            bounds = *child_rect;
        }
        else
        {
            lh_math_rect_t combined;
            lh_math_rect_union(lh_addr_of(bounds), child_rect, lh_addr_of(combined));
            bounds = combined;
        }
    }
    lh_ui_group_set_rect(self, lh_addr_of(bounds));
}

lh_void
lh_ui_group_add_damage(lh_math_rect_t *damage, const lh_math_rect_t *rect)
{
    if (lh_math_rect_is_empty(damage))
    {
        *damage = *rect;
        return;
    }
    lh_math_rect_t combined;
    lh_math_rect_union(damage, rect, lh_addr_of(combined));
    *damage = combined;
}

lh_sindex_t
lh_ui_group_hit_test(const lh_ui_group_t *self, lh_math_scalar_t x, lh_math_scalar_t y)
{
    const lh_ui_widget_t *widgets = lh_ui_group_get_widgets(self);
    const lh_usize_t count = lh_ui_group_get_count(self);
    lh_math_point_t point;
    lh_math_point_init(lh_addr_of(point), x, y);
    for (lh_usize_t i = count; i > 0U; --i)
    {
        const lh_usize_t idx = i - 1U;
        if (lh_math_rect_contains_point(lh_ui_widget_get_rect(widgets + idx), point))
        {
            return lh_cast_static(lh_sindex_t, idx);
        }
    }
    return -1;
}

lh_bool_t
lh_ui_group_try_handle(lh_ui_group_t *self, const lh_input_event_t *event, lh_math_rect_t *damage)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(event);
    lh_assert_runtime_ref(damage);

    lh_math_rect_init_empty(damage);
    const lh_input_kind_t kind = lh_input_event_get_kind(event);
    const lh_usize_t count = lh_ui_group_get_count(self);
    lh_ui_widget_t *widgets = lh_ui_group_get_widgets_mut(self);

    if (kind == lh_input_kind_navigate)
    {
        const lh_s32_t dx = lh_input_event_get_dx(event);
        const lh_s32_t dy = lh_input_event_get_dy(event);
        const lh_s32_t delta = lh_math_ne(dx, 0) ? dx : dy;
        lh_return_if(lh_math_eq(delta, 0) || lh_math_eq(count, 0U), lh_bool_false);

        const lh_sindex_t prev = lh_ui_group_get_active(self);
        const lh_sindex_t step = lh_math_gt(delta, 0) ? 1 : -1;
        lh_sindex_t start = prev;
        if (lh_math_lt(start, 0))
        {
            start = lh_math_gt(step, 0) ? -1 : lh_cast_static(lh_sindex_t, count);
        }

        lh_sindex_t next = -1;
        for (lh_usize_t n = 0U; n < count; ++n)
        {
            start += step;
            if (lh_math_ge(start, lh_cast_static(lh_sindex_t, count)))
            {
                start = 0;
            }
            else if (lh_math_lt(start, 0))
            {
                start = lh_cast_static(lh_sindex_t, count - 1U);
            }
            if (lh_ui_widget_is_focusable(widgets + start))
            {
                next = start;
                break;
            }
        }

        lh_return_if(lh_math_lt(next, 0) || lh_math_eq(next, prev), lh_bool_false);
        if (lh_math_ge(prev, 0) && lh_math_lt(prev, lh_cast_static(lh_sindex_t, count)))
        {
            lh_ui_widget_set_active(widgets + prev, lh_bool_false);
            lh_ui_group_add_damage(damage, lh_ui_widget_get_rect(widgets + prev));
        }
        lh_ui_widget_set_active(widgets + next, lh_bool_true);
        lh_ui_group_set_active(self, next);
        lh_ui_group_add_damage(damage, lh_ui_widget_get_rect(widgets + next));
        return lh_bool_true;
    }

    if (kind == lh_input_kind_activate || kind == lh_input_kind_text ||
        kind == lh_input_kind_key_down || kind == lh_input_kind_key_up)
    {
        const lh_sindex_t active = lh_ui_group_get_active(self);
        lh_return_if(lh_math_lt(active, 0) ||
                         lh_math_ge(active, lh_cast_static(lh_sindex_t, count)),
                     lh_bool_false);
        if (lh_ui_widget_try_handle(widgets + active, event))
        {
            lh_ui_group_add_damage(damage, lh_ui_widget_get_rect(widgets + active));
            return lh_bool_true;
        }
        return lh_bool_false;
    }

    if (kind == lh_input_kind_pointer_enter || kind == lh_input_kind_pointer_leave ||
        kind == lh_input_kind_pointer_cancel)
    {
        lh_bool_t changed = lh_bool_false;
        for (lh_usize_t i = 0U; i < count; ++i)
        {
            if (lh_ui_widget_try_handle(widgets + i, event))
            {
                lh_ui_group_add_damage(damage, lh_ui_widget_get_rect(widgets + i));
                changed = lh_bool_true;
            }
        }
        return changed;
    }

    if (kind == lh_input_kind_pointer_move || kind == lh_input_kind_pointer_down ||
        kind == lh_input_kind_pointer_up || kind == lh_input_kind_click ||
        kind == lh_input_kind_wheel)
    {
        const lh_sindex_t hit =
            lh_ui_group_hit_test(self, lh_input_coord_to_int(lh_input_event_get_x(event)),
                                 lh_input_coord_to_int(lh_input_event_get_y(event)));
        lh_return_if(lh_math_lt(hit, 0), lh_bool_false);
        lh_bool_t focus_changed = lh_bool_false;
        if (kind == lh_input_kind_pointer_down && lh_ui_widget_is_focusable(widgets + hit))
        {
            const lh_sindex_t prev = lh_ui_group_get_active(self);
            if (lh_math_ne(prev, hit))
            {
                if (lh_math_ge(prev, 0) && lh_math_lt(prev, lh_cast_static(lh_sindex_t, count)))
                {
                    lh_ui_widget_set_active(widgets + prev, lh_bool_false);
                    lh_ui_group_add_damage(damage, lh_ui_widget_get_rect(widgets + prev));
                }
                lh_ui_widget_set_active(widgets + hit, lh_bool_true);
                lh_ui_group_set_active(self, hit);
                lh_ui_group_add_damage(damage, lh_ui_widget_get_rect(widgets + hit));
                focus_changed = lh_bool_true;
            }
        }
        if (lh_ui_widget_try_handle(widgets + hit, event))
        {
            lh_ui_group_add_damage(damage, lh_ui_widget_get_rect(widgets + hit));
            return lh_bool_true;
        }
        return focus_changed;
    }

    return lh_bool_false;
}

lh_void
lh_ui_group_paint_children(const lh_ui_group_t *self, lh_draw_canvas_t *canvas)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(canvas);

    const lh_ui_widget_t *widgets = lh_ui_group_get_widgets(self);
    const lh_usize_t count = lh_ui_group_get_count(self);
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        const lh_ui_widget_t *child = widgets + i;
        if (!lh_draw_canvas_is_rect_visible(canvas, lh_ui_widget_get_rect(child)))
        {
            continue;
        }
        lh_ui_widget_paint(child, canvas);
    }
}

lh_void
lh_ui_group_paint(const lh_ui_group_t *self, lh_draw_canvas_t *canvas)
{
    lh_draw_canvas_begin_chunk(canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_group_paint_children(self, canvas);
    lh_draw_canvas_end_chunk(canvas);
}

const lh_math_rect_t *
lh_ui_group_widget_get_rect(const lh_ptr instance)
{
    return lh_ui_group_get_rect(lh_cast_static(const lh_ui_group_t *, instance));
}

lh_void
lh_ui_group_widget_measure(const lh_ptr instance, const lh_math_size_t *available,
                           lh_math_size_t *out_desired)
{
    const lh_ui_group_t *self = lh_cast_static(const lh_ui_group_t *, instance);
    const lh_ui_widget_t *widgets = lh_ui_group_get_widgets(self);
    const lh_usize_t count = lh_ui_group_get_count(self);
    const lh_ui_layout_t *layout = lh_ui_group_get_layout(self);
    const lh_ui_grid_t *grid = lh_ui_group_get_grid(self);
    const lh_ui_wrap_t *wrap = lh_ui_group_get_wrap(self);
    if (lh_null_ne(layout))
    {
        lh_ui_layout_measure(layout, widgets, count, available, out_desired);
        return;
    }
    if (lh_null_ne(grid))
    {
        lh_ui_grid_measure(grid, widgets, count, available, out_desired);
        return;
    }
    if (lh_null_ne(wrap))
    {
        lh_ui_wrap_measure(wrap, widgets, count, available, out_desired);
        return;
    }
    const lh_math_rect_t *rect = lh_ui_group_get_rect(self);
    lh_math_size_init(out_desired, lh_math_rect_get_width(rect), lh_math_rect_get_height(rect));
}

lh_void
lh_ui_group_widget_arrange(lh_ptr instance, const lh_math_rect_t *rect)
{
    lh_ui_group_t *self = lh_cast_static(lh_ui_group_t *, instance);
    lh_ui_group_set_rect(self, rect);
    lh_ui_widget_t *widgets = lh_ui_group_get_widgets_mut(self);
    const lh_usize_t count = lh_ui_group_get_count(self);
    const lh_ui_layout_t *layout = lh_ui_group_get_layout(self);
    const lh_ui_grid_t *grid = lh_ui_group_get_grid(self);
    const lh_ui_wrap_t *wrap = lh_ui_group_get_wrap(self);
    if (lh_null_ne(layout))
    {
        lh_ui_layout_arrange(layout, widgets, count, rect);
    }
    else if (lh_null_ne(grid))
    {
        lh_ui_grid_arrange(grid, widgets, count, rect);
    }
    else if (lh_null_ne(wrap))
    {
        lh_ui_wrap_arrange(wrap, widgets, count, rect);
    }
}

lh_void
lh_ui_group_widget_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    lh_ui_group_paint_children(lh_cast_static(const lh_ui_group_t *, instance), canvas);
}

lh_bool_t
lh_ui_group_widget_try_handle(lh_ptr instance, const lh_input_event_t *event)
{
    lh_math_rect_t unused_damage;
    return lh_ui_group_try_handle(lh_cast_static(lh_ui_group_t *, instance), event,
                                  lh_addr_of(unused_damage));
}

lh_void
lh_ui_group_widget_set_active(lh_ptr instance, lh_bool_t active)
{
    lh_ui_group_t *self = lh_cast_static(lh_ui_group_t *, instance);
    if (!active)
    {
        const lh_sindex_t prev = lh_ui_group_get_active(self);
        const lh_usize_t count = lh_ui_group_get_count(self);
        if (lh_math_ge(prev, 0) && lh_math_lt(prev, lh_cast_static(lh_sindex_t, count)))
        {
            lh_ui_widget_set_active(lh_ui_group_get_widgets_mut(self) + prev, lh_bool_false);
            lh_ui_group_set_active(self, -1);
        }
    }
}

static const lh_ui_widget_api_t lh_ui_group_widget_api = {
    lh_ui_group_widget_get_rect, lh_ui_group_widget_measure,    lh_ui_group_widget_arrange,
    lh_ui_group_widget_paint,    lh_ui_group_widget_try_handle, lh_ui_group_widget_set_active};

const lh_ui_widget_api_t *
lh_ui_group_get_widget_api(void)
{
    return lh_addr_of(lh_ui_group_widget_api);
}
