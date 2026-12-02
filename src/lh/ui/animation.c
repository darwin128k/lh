/** @file animation.c @brief Allocation-free scalar tweening for UI properties.
 */

#include <lh/ui/animation.h>

#include <lh/core/null.h>
#include <lh/ui/animation/ease.h>

lh_ui_animation_value_changed_cb
lh_ui_animation_get_value_changed(const lh_ui_animation_t *self)
{
    return self->value_changed;
}

void
lh_ui_animation_set_value_changed(lh_ui_animation_t *self,
                                  lh_ui_animation_value_changed_cb callback)
{
    self->value_changed = callback;
}

const void *
lh_ui_animation_get_context(const lh_ui_animation_t *self)
{
    return self->context;
}

void *
lh_ui_animation_get_context_mut(lh_ui_animation_t *self)
{
    return self->context;
}

void
lh_ui_animation_set_context(lh_ui_animation_t *self, void *context)
{
    self->context = context;
}

lh_u32_t
lh_ui_animation_get_started_at(const lh_ui_animation_t *self)
{
    return self->started_at;
}

void
lh_ui_animation_set_started_at(lh_ui_animation_t *self, lh_u32_t value)
{
    self->started_at = value;
}

lh_u16_t
lh_ui_animation_get_from(const lh_ui_animation_t *self)
{
    return self->from;
}

void
lh_ui_animation_set_from(lh_ui_animation_t *self, lh_u16_t value)
{
    self->from = value;
}

lh_u16_t
lh_ui_animation_get_to(const lh_ui_animation_t *self)
{
    return self->to;
}

void
lh_ui_animation_set_to(lh_ui_animation_t *self, lh_u16_t value)
{
    self->to = value;
}

lh_u16_t
lh_ui_animation_get_value(const lh_ui_animation_t *self)
{
    return self->value;
}

void
lh_ui_animation_set_value(lh_ui_animation_t *self, lh_u16_t value)
{
    self->value = value;
}

lh_u16_t
lh_ui_animation_get_duration(const lh_ui_animation_t *self)
{
    return self->duration;
}

void
lh_ui_animation_set_duration(lh_ui_animation_t *self, lh_u16_t value)
{
    self->duration = value;
}

lh_ui_animation_easing_t
lh_ui_animation_get_easing(const lh_ui_animation_t *self)
{
    return self->easing;
}

void
lh_ui_animation_set_easing(lh_ui_animation_t *self, lh_ui_animation_easing_t value)
{
    self->easing = value;
}

lh_bool_t
lh_ui_animation_is_running(const lh_ui_animation_t *self)
{
    return self->running;
}

void
lh_ui_animation_set_running(lh_ui_animation_t *self, lh_bool_t value)
{
    self->running = value;
}

void
lh_ui_animation_init(lh_ui_animation_t *self)
{
    lh_ui_animation_set_value_changed(self, lh_null);
    lh_ui_animation_set_context(self, lh_null);
    lh_ui_animation_set_started_at(self, 0);
    lh_ui_animation_set_from(self, 0);
    lh_ui_animation_set_to(self, 0);
    lh_ui_animation_set_value(self, 0);
    lh_ui_animation_set_duration(self, 0);
    lh_ui_animation_set_easing(self, LH_UI_ANIMATION_EASING_LINEAR);
    lh_ui_animation_set_running(self, lh_bool_false);
}

void
lh_ui_animation_stop(lh_ui_animation_t *self)
{
    lh_ui_animation_set_running(self, lh_bool_false);
}

lh_bool_t
lh_ui_animation_try_start(lh_ui_animation_t *self, lh_u16_t from, lh_u16_t to, lh_u16_t duration,
                          lh_u32_t now, lh_ui_animation_easing_t easing,
                          lh_ui_animation_value_changed_cb changed, void *context)
{
    lh_u16_t initial;

    if (easing < LH_UI_ANIMATION_EASING_LINEAR || easing >= LH_UI_ANIMATION_EASING_END)
    {
        return lh_bool_false;
    }
    initial = duration == 0 ? to : from;
    lh_ui_animation_set_from(self, from);
    lh_ui_animation_set_to(self, to);
    lh_ui_animation_set_value(self, initial);
    lh_ui_animation_set_duration(self, duration);
    lh_ui_animation_set_started_at(self, now);
    lh_ui_animation_set_easing(self, easing);
    lh_ui_animation_set_value_changed(self, changed);
    lh_ui_animation_set_context(self, context);
    lh_ui_animation_set_running(self, duration != 0 ? lh_bool_true : lh_bool_false);
    if (changed != lh_null)
    {
        changed(context, self, initial);
    }
    return lh_bool_true;
}

lh_bool_t
lh_ui_animation_update(lh_ui_animation_t *self, lh_u32_t now)
{
    lh_u32_t elapsed;
    lh_u16_t next;

    if (!lh_ui_animation_is_running(self))
    {
        return lh_bool_false;
    }
    elapsed = now - lh_ui_animation_get_started_at(self);
    if (elapsed >= lh_ui_animation_get_duration(self))
    {
        next = lh_ui_animation_get_to(self);
        lh_ui_animation_set_running(self, lh_bool_false);
    }
    else
    {
        lh_u8_t progress = (lh_u8_t)(elapsed * 255u / lh_ui_animation_get_duration(self));
        lh_u8_t eased = lh_ui_animation_ease(progress, lh_ui_animation_get_easing(self));
        lh_s32_t difference =
            (lh_s32_t)lh_ui_animation_get_to(self) - lh_ui_animation_get_from(self);
        lh_s32_t scaled = difference * eased;
        if (scaled >= 0)
        {
            scaled = (scaled + 127) / 255;
        }
        else
        {
            scaled = (scaled - 127) / 255;
        }
        next = (lh_u16_t)((lh_s32_t)lh_ui_animation_get_from(self) + scaled);
    }

    if (next != lh_ui_animation_get_value(self))
    {
        lh_ui_animation_set_value(self, next);
        lh_ui_animation_value_changed_cb changed = lh_ui_animation_get_value_changed(self);
        if (changed != lh_null)
        {
            changed(lh_ui_animation_get_context_mut(self), self, next);
        }
    }
    return lh_ui_animation_is_running(self);
}
