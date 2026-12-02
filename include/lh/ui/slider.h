/**
 * @file slider.h
 * @brief ::lh_ui_slider_t — a focusable range control for keys, touch and mouse.
 *
 * Range values and callback context are owned by the caller. The scene routes
 * directional input to a focused slider and captures pointers while dragging.
 */

#ifndef LH_UI_SLIDER_H
#define LH_UI_SLIDER_H

#include <lh/ui/object.h>
#include <lh/ui/painter.h>
#include <lh/ui/slider/changed/cb.h>
#include <lh/ui/slider/fields.h>

typedef struct lh_ui_slider
{
    lh_ui_slider_fields(lh_ui_object_t, lh_ui_slider_changed_cb, void *, lh_u16_t, lh_bool_t,
                        lh_u8_t);
} lh_ui_slider_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_ui_object_t *
lh_ui_slider_get_object(lh_ui_slider_t *self);

lh_u16_t
lh_ui_slider_get_minimum(const lh_ui_slider_t *self);

lh_u16_t
lh_ui_slider_get_maximum(const lh_ui_slider_t *self);

lh_u16_t
lh_ui_slider_get_value(const lh_ui_slider_t *self);

lh_u16_t
lh_ui_slider_get_step(const lh_ui_slider_t *self);

lh_bool_t
lh_ui_slider_is_vertical(const lh_ui_slider_t *self);

lh_bool_t
lh_ui_slider_is_dragging(const lh_ui_slider_t *self);

void
lh_ui_slider_set_range(lh_ui_slider_t *self, lh_u16_t minimum, lh_u16_t maximum);

void
lh_ui_slider_set_value(lh_ui_slider_t *self, lh_u16_t value);

void
lh_ui_slider_set_step(lh_ui_slider_t *self, lh_u16_t step);

void
lh_ui_slider_set_vertical(lh_ui_slider_t *self, lh_bool_t vertical);

void
lh_ui_slider_set_changed(lh_ui_slider_t *self, lh_ui_slider_changed_cb callback, void *context);

void
lh_ui_slider_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused);
void
lh_ui_slider_init(lh_ui_slider_t *self, const lh_ui_rect_t *bounds, const lh_ui_style_t *style);

LH_COMPILER_EXTERN_C_END

#endif
