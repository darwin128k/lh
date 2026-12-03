/** @file clip.c @brief Level-1 accessors of ::lh_ui_scene_paint_clip_t. */

#include <lh/ui/scene/paint/clip.h>

#include <lh/core/util/addr.h>

const lh_math_rect_t *
lh_ui_scene_paint_clip_get_clip(const lh_ui_scene_paint_clip_t *self)
{
    return lh_addr_of(self->clip);
}

void
lh_ui_scene_paint_clip_set_clip(lh_ui_scene_paint_clip_t *self, lh_math_rect_t clip)
{
    self->clip = clip;
}

lh_s16_t
lh_ui_scene_paint_clip_get_origin_x(const lh_ui_scene_paint_clip_t *self)
{
    return self->origin_x;
}

void
lh_ui_scene_paint_clip_set_origin_x(lh_ui_scene_paint_clip_t *self, lh_s16_t origin_x)
{
    self->origin_x = origin_x;
}

lh_s16_t
lh_ui_scene_paint_clip_get_origin_y(const lh_ui_scene_paint_clip_t *self)
{
    return self->origin_y;
}

void
lh_ui_scene_paint_clip_set_origin_y(lh_ui_scene_paint_clip_t *self, lh_s16_t origin_y)
{
    self->origin_y = origin_y;
}

lh_u8_t
lh_ui_scene_paint_clip_get_opacity(const lh_ui_scene_paint_clip_t *self)
{
    return self->opacity;
}

void
lh_ui_scene_paint_clip_set_opacity(lh_ui_scene_paint_clip_t *self, lh_u8_t opacity)
{
    self->opacity = opacity;
}

lh_bool_t
lh_ui_scene_paint_clip_is_valid(const lh_ui_scene_paint_clip_t *self)
{
    return self->valid;
}

void
lh_ui_scene_paint_clip_set_valid(lh_ui_scene_paint_clip_t *self, lh_bool_t valid)
{
    self->valid = valid;
}
