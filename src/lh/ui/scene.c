/**
 * @file scene.c
 * @brief An OS-free UI scene that routes input and paints buttons.
 */

#include <lh/ui/scene.h>

#include <lh/core/assert/runtime.h>

const lh_ui_button_t *const *
lh_ui_scene_get_buttons(const lh_ui_scene_t *self)
{
    lh_assert_runtime_ref(self);
    return (const lh_ui_button_t *const *)self->buttons;
}

lh_ui_button_t **
lh_ui_scene_get_buttons_mut(lh_ui_scene_t *self)
{
    lh_assert_runtime_ref(self);
    return self->buttons;
}

lh_usize_t
lh_ui_scene_get_count(const lh_ui_scene_t *self)
{
    lh_assert_runtime_ref(self);
    return self->count;
}

lh_ui_scene_state_t
lh_ui_scene_get_active(const lh_ui_scene_t *self)
{
    lh_assert_runtime_ref(self);
    return self->active;
}

lh_void
lh_ui_scene_set_buttons(lh_ui_scene_t *self, lh_ui_button_t **buttons)
{
    lh_assert_runtime_ref(self);
    self->buttons = buttons;
}

lh_void
lh_ui_scene_set_count(lh_ui_scene_t *self, lh_usize_t count)
{
    lh_assert_runtime_ref(self);
    self->count = count;
}

lh_void
lh_ui_scene_set_active(lh_ui_scene_t *self, lh_ui_scene_state_t active)
{
    lh_assert_runtime_ref(self);
    self->active = active;
}

lh_void
lh_ui_scene_init(lh_ui_scene_t *self, lh_ui_button_t **buttons, lh_usize_t count)
{
    lh_assert_runtime_ref(self);
    lh_ui_scene_set_buttons(self, buttons);
    lh_ui_scene_set_count(self, count);
    lh_ui_scene_set_active(self, -1);
}

lh_bool_t
lh_ui_scene_try_handle(lh_ui_scene_t *self, const lh_input_event_t *event, lh_math_rect_t *damage)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(event);
    lh_assert_runtime_ref(damage);

    lh_math_rect_init_empty(damage);
    const lh_input_kind_t kind = lh_input_event_get_kind(event);
    const lh_usize_t count = lh_ui_scene_get_count(self);
    lh_ui_button_t **buttons = lh_ui_scene_get_buttons_mut(self);

    if (kind == lh_input_kind_navigate)
    {
        if (count == 0U)
        {
            return lh_bool_false;
        }

        lh_ui_scene_state_t active = lh_ui_scene_get_active(self);
        const lh_s32_t dx = lh_input_event_get_dx(event);
        const lh_s32_t dy = lh_input_event_get_dy(event);
        const lh_s32_t steps[2] = {dx, dy};
        lh_bool_t changed = lh_bool_false;
        for (lh_usize_t axis = 0U; axis < 2U; ++axis)
        {
            if (steps[axis] == 0)
            {
                continue;
            }
            const lh_sindex_t direction = steps[axis] > 0 ? 1 : -1;
            if (active < 0)
            {
                active = direction > 0 ? 0 : (lh_sindex_t)(count - 1U);
            }
            else if (direction > 0)
            {
                active = active + 1 >= (lh_sindex_t)count ? 0 : active + 1;
            }
            else
            {
                active = active == 0 ? (lh_sindex_t)(count - 1U) : active - 1;
            }
            changed = lh_bool_true;
        }

        if (changed)
        {
            const lh_ui_scene_state_t previous = lh_ui_scene_get_active(self);
            if (previous >= 0 && previous < (lh_sindex_t)count)
            {
                lh_ui_button_set_active(buttons[previous], lh_bool_false);
            }
            lh_ui_scene_set_active(self, active);
            lh_ui_button_set_active(buttons[active], lh_bool_true);
        }
        return changed;
    }

    if (kind == lh_input_kind_activate)
    {
        const lh_ui_scene_state_t active = lh_ui_scene_get_active(self);
        if (active >= 0 && active < (lh_sindex_t)count)
        {
            return lh_ui_button_try_handle(buttons[active], event);
        }
        return lh_bool_false;
    }

    const lh_bool_t pointer_kind =
        kind == lh_input_kind_pointer_move || kind == lh_input_kind_pointer_enter ||
        kind == lh_input_kind_pointer_leave || kind == lh_input_kind_pointer_down ||
        kind == lh_input_kind_pointer_up || kind == lh_input_kind_pointer_cancel ||
        kind == lh_input_kind_click;
    if (!pointer_kind || count == 0U)
    {
        return lh_bool_false;
    }

    lh_math_point_t point;
    lh_math_point_init(&point, lh_input_coord_to_int(lh_input_event_get_x(event)),
                       lh_input_coord_to_int(lh_input_event_get_y(event)));
    lh_bool_t changed = lh_bool_false;
    if (kind == lh_input_kind_pointer_enter || kind == lh_input_kind_pointer_leave)
    {
        for (lh_usize_t i = 0U; i < count; ++i)
        {
            const lh_bool_t button_changed = lh_ui_button_try_handle(buttons[i], event);
            if (button_changed)
            {
                if (changed)
                {
                    lh_math_rect_t union_rect;
                    lh_math_rect_union(damage, lh_ui_button_get_rect(buttons[i]), &union_rect);
                    *damage = union_rect;
                }
                else
                {
                    lh_math_rect_copy(lh_ui_button_get_rect(buttons[i]), damage);
                    changed = lh_bool_true;
                }
            }
        }
        return changed;
    }

    lh_sindex_t target = -1;
    for (lh_sindex_t i = (lh_sindex_t)count - 1; i >= 0; --i)
    {
        if (lh_math_rect_contains_point(lh_ui_button_get_rect(buttons[i]), point))
        {
            target = i;
            break;
        }
    }
    if (target >= 0)
    {
        changed = lh_ui_button_try_handle(buttons[target], event);
        if (changed)
        {
            lh_math_rect_copy(lh_ui_button_get_rect(buttons[target]), damage);
        }
    }
    return changed;
}

lh_void
lh_ui_scene_paint(const lh_ui_scene_t *self, lh_draw_canvas_t *canvas)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(canvas);
    lh_draw_canvas_begin_chunk(canvas, LH_DRAW_CHUNK_FLAG_NONE);
    const lh_usize_t count = lh_ui_scene_get_count(self);
    const lh_ui_button_t *const *buttons = lh_ui_scene_get_buttons(self);
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_ui_button_paint(buttons[i], canvas);
    }
    lh_draw_canvas_end_chunk(canvas);
}
