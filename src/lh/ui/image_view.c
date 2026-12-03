/** @file image_view.c @brief Generic scene image view. */

#include <lh/ui/image_view.h>

#include <lh/core/util/addr.h>

static const lh_ui_object_class_t lh_ui_image_view_stretch_class = {lh_ui_image_view_paint_stretch,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null};
static const lh_ui_object_class_t lh_ui_image_view_contain_class = {lh_ui_image_view_paint_contain,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null,
                                                                    lh_null};

lh_ui_object_t *
lh_ui_image_view_get_object_mut(lh_ui_image_view_t *self)
{
    return &self->object;
}

lh_u16_t
lh_ui_image_view_get_image(const lh_ui_image_view_t *self)
{
    return self->image;
}

lh_ui_image_fit_t
lh_ui_image_view_get_fit(const lh_ui_image_view_t *self)
{
    return self->fit;
}

void
lh_ui_image_view_set_image(lh_ui_image_view_t *self, lh_u16_t image)
{
    self->image = image;
}

void
lh_ui_image_view_set_fit(lh_ui_image_view_t *self, lh_ui_image_fit_t fit)
{
    self->fit = fit;
}

void
lh_ui_image_view_paint_stretch(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                               const lh_math_rect_t *bounds, lh_bool_t focused)
{
    (void)focused;
    lh_ui_painter_draw_image(painter, bounds,
                             lh_ui_image_view_get_image((const lh_ui_image_view_t *)object));
}

void
lh_ui_image_view_paint_contain(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                               const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_image_view_t *self = (const lh_ui_image_view_t *)object;
    lh_math_rect_t draw_bounds;
    lh_u16_t source_width, source_height;
    lh_math_rect_init(&draw_bounds, lh_math_rect_get_x(bounds), lh_math_rect_get_y(bounds),
                   lh_math_rect_get_width(bounds), lh_math_rect_get_height(bounds));

    (void)focused;
    if (lh_math_rect_get_width(bounds) != 0 && lh_math_rect_get_height(bounds) != 0 &&
        lh_ui_painter_try_get_image_size(painter, lh_ui_image_view_get_image(self), &source_width,
                                         &source_height))
    {
        lh_u16_t view_width = lh_math_rect_get_width(bounds);
        lh_u16_t view_height = lh_math_rect_get_height(bounds);
        lh_u16_t draw_width, draw_height;

        if ((lh_u32_t)view_width * source_height <= (lh_u32_t)view_height * source_width)
        {
            draw_width = view_width;
            draw_height = (lh_u16_t)(((lh_u32_t)view_width * source_height) / source_width);
            if (draw_height == 0)
            {
                draw_height = 1;
            }
        }
        else
        {
            draw_height = view_height;
            draw_width = (lh_u16_t)(((lh_u32_t)view_height * source_width) / source_height);
            if (draw_width == 0)
            {
                draw_width = 1;
            }
        }
        lh_math_rect_init(&draw_bounds,
                       (lh_s16_t)(lh_math_rect_get_x(bounds) + (view_width - draw_width) / 2),
                       (lh_s16_t)(lh_math_rect_get_y(bounds) + (view_height - draw_height) / 2),
                       draw_width, draw_height);
    }
    lh_ui_painter_draw_image(painter, &draw_bounds, lh_ui_image_view_get_image(self));
}

void
lh_ui_image_view_change_fit(lh_ui_image_view_t *self, lh_ui_image_fit_t fit)
{
    if (fit != LH_UI_IMAGE_FIT_STRETCH && fit != LH_UI_IMAGE_FIT_CONTAIN)
    {
        return;
    }
    if (lh_ui_image_view_get_fit(self) == fit)
    {
        return;
    }
    lh_ui_image_view_set_fit(self, fit);
    lh_ui_object_set_class(lh_ui_image_view_get_object_mut(self),
                           fit == LH_UI_IMAGE_FIT_CONTAIN ? &lh_ui_image_view_contain_class
                                                          : &lh_ui_image_view_stretch_class);
}

lh_bool_t
lh_ui_image_view_try_measure(const lh_ui_image_view_t *self, lh_ui_painter_t *painter,
                             lh_u16_t *width, lh_u16_t *height)
{
    return lh_ui_painter_try_get_image_size(painter, lh_ui_image_view_get_image(self), width,
                                            height);
}

void
lh_ui_image_view_init(lh_ui_image_view_t *self, const lh_math_rect_t *bounds, lh_u16_t image)
{
    lh_ui_object_init(lh_ui_image_view_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_image_view_get_object_mut(self), &lh_ui_image_view_stretch_class);
    lh_ui_image_view_set_image(self, image);
    lh_ui_image_view_set_fit(self, LH_UI_IMAGE_FIT_STRETCH);
}

void
lh_ui_image_view_change_image(lh_ui_image_view_t *self, lh_u16_t image)
{
    if (lh_ui_image_view_get_image(self) == image)
    {
        return;
    }
    lh_ui_image_view_set_image(self, image);
    lh_ui_object_invalidate(lh_ui_image_view_get_object_mut(self));
}

void
lh_ui_image_view_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_image_view_t *self = (const lh_ui_image_view_t *)object;
    if (lh_ui_image_view_get_fit(self) == LH_UI_IMAGE_FIT_CONTAIN)
    {
        lh_ui_image_view_paint_contain(object, painter, bounds, focused);
    }
    else
    {
        lh_ui_image_view_paint_stretch(object, painter, bounds, focused);
    }
}

lh_bool_t
lh_ui_image_view_measure(lh_ui_image_view_t *self, lh_ui_painter_t *painter)
{
    lh_u16_t width, height;
    if (!lh_ui_image_view_try_measure(self, painter, &width, &height))
    {
        return lh_bool_false;
    }
    lh_ui_object_set_preferred_size(lh_ui_image_view_get_object_mut(self), width, height);
    return lh_bool_true;
}
