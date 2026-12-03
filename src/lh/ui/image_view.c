/** @file image_view.c @brief Generic scene image view. */

#include <lh/ui/image_view.h>

#include <lh/core/math/fit.h>
#include <lh/core/util/addr.h>
#include <lh/ui/box.h>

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
lh_ui_image_view_get_contain_bounds(const lh_ui_image_view_t *self, lh_ui_painter_t *painter,
                                    const lh_math_rect_t *content, lh_math_rect_t *out)
{
    lh_u16_t source_width;
    lh_u16_t source_height;
    lh_math_rect_t fit;

    /* The fit is measured from the content's corner; it is moved there after. */
    if (!lh_ui_painter_try_get_image_size(painter, lh_ui_image_view_get_image(self), &source_width,
                                          &source_height) ||
        !lh_math_fit_try_rect(&fit, source_width, source_height, lh_math_rect_get_width(content),
                              lh_math_rect_get_height(content)))
    {
        *out = *content;
        return;
    }
    lh_math_rect_offset(&fit, lh_math_rect_get_x(content), lh_math_rect_get_y(content), out);
}

void
lh_ui_image_view_paint_stretch(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                               const lh_math_rect_t *bounds, lh_bool_t focused)
{
    lh_math_rect_t content;

    lh_ui_box_paint_object(object, painter, bounds, focused);
    lh_ui_box_get_object_content(object, bounds, &content);
    lh_ui_painter_draw_image(painter, &content,
                             lh_ui_image_view_get_image((const lh_ui_image_view_t *)object));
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
lh_ui_image_view_paint_contain(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                               const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_image_view_t *self = (const lh_ui_image_view_t *)object;
    lh_math_rect_t content;

    lh_ui_box_paint_object(object, painter, bounds, focused);
    lh_ui_box_get_object_content(object, bounds, &content);
    lh_math_rect_t image;

    lh_ui_image_view_get_contain_bounds(self, painter, &content, &image);
    lh_ui_painter_draw_image(painter, &image, lh_ui_image_view_get_image(self));
}

lh_bool_t
lh_ui_image_view_measure(lh_ui_image_view_t *self, lh_ui_painter_t *painter)
{
    lh_u16_t width;
    lh_u16_t height;

    if (!lh_ui_image_view_try_measure(self, painter, &width, &height))
    {
        return lh_bool_false;
    }
    lh_u16_t top;
    lh_u16_t right;
    lh_u16_t bottom;
    lh_u16_t left;

    /* The box around the image: its border and its padding, as in CSS. */
    lh_ui_box_get_object_insets(lh_ui_image_view_get_object_mut(self), &top, &right, &bottom,
                                &left);
    const lh_u32_t measured_width = (lh_u32_t)width + left + right;
    const lh_u32_t measured_height = (lh_u32_t)height + top + bottom;

    if (measured_width > LH_U16_T_MAX || measured_height > LH_U16_T_MAX)
    {
        return lh_bool_false;
    }
    lh_ui_object_set_preferred_size(lh_ui_image_view_get_object_mut(self), (lh_u16_t)measured_width,
                                    (lh_u16_t)measured_height);
    return lh_bool_true;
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
