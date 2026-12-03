/** @file nine_slice.c @brief Backend-neutral nine-part image frame. */

#include <lh/ui/nine_slice.h>

#include <lh/core/util/addr.h>

static const lh_ui_object_class_t lh_ui_nine_slice_class = {lh_ui_nine_slice_paint,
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
lh_ui_nine_slice_get_object_mut(lh_ui_nine_slice_t *self)
{
    return &self->object;
}

const lh_u16_t *
lh_ui_nine_slice_get_images(const lh_ui_nine_slice_t *self)
{
    return self->images;
}

lh_u16_t *
lh_ui_nine_slice_get_images_mut(lh_ui_nine_slice_t *self)
{
    return self->images;
}

lh_u8_t
lh_ui_nine_slice_get_inset_top(const lh_ui_nine_slice_t *self)
{
    return self->inset_top;
}

void
lh_ui_nine_slice_set_inset_top(lh_ui_nine_slice_t *self, lh_u8_t inset_top)
{
    self->inset_top = inset_top;
}

lh_u8_t
lh_ui_nine_slice_get_inset_right(const lh_ui_nine_slice_t *self)
{
    return self->inset_right;
}

void
lh_ui_nine_slice_set_inset_right(lh_ui_nine_slice_t *self, lh_u8_t inset_right)
{
    self->inset_right = inset_right;
}

lh_u8_t
lh_ui_nine_slice_get_inset_bottom(const lh_ui_nine_slice_t *self)
{
    return self->inset_bottom;
}

void
lh_ui_nine_slice_set_inset_bottom(lh_ui_nine_slice_t *self, lh_u8_t inset_bottom)
{
    self->inset_bottom = inset_bottom;
}

lh_u8_t
lh_ui_nine_slice_get_inset_left(const lh_ui_nine_slice_t *self)
{
    return self->inset_left;
}

void
lh_ui_nine_slice_set_inset_left(lh_ui_nine_slice_t *self, lh_u8_t inset_left)
{
    self->inset_left = inset_left;
}

lh_u16_t
lh_ui_nine_slice_get_image(const lh_ui_nine_slice_t *self, lh_ui_nine_slice_part_t part)
{
    if ((lh_u8_t)part >= LH_UI_NINE_SLICE_PART_COUNT)
    {
        return LH_UI_NINE_SLICE_NO_IMAGE;
    }
    return lh_ui_nine_slice_get_images(self)[(lh_u8_t)part];
}

void
lh_ui_nine_slice_get_insets(const lh_ui_nine_slice_t *self, lh_u8_t *top, lh_u8_t *right,
                            lh_u8_t *bottom, lh_u8_t *left)
{
    if (top != lh_null)
    {
        *top = lh_ui_nine_slice_get_inset_top(self);
    }
    if (right != lh_null)
    {
        *right = lh_ui_nine_slice_get_inset_right(self);
    }
    if (bottom != lh_null)
    {
        *bottom = lh_ui_nine_slice_get_inset_bottom(self);
    }
    if (left != lh_null)
    {
        *left = lh_ui_nine_slice_get_inset_left(self);
    }
}

void
lh_ui_nine_slice_init(lh_ui_nine_slice_t *self, const lh_math_rect_t *bounds, const lh_u16_t *images,
                      lh_u8_t top, lh_u8_t right, lh_u8_t bottom, lh_u8_t left)
{
    lh_ui_object_init(lh_ui_nine_slice_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_nine_slice_get_object_mut(self), &lh_ui_nine_slice_class);
    for (lh_u8_t i = 0; i < LH_UI_NINE_SLICE_PART_COUNT; ++i)
    {
        lh_ui_nine_slice_get_images_mut(self)[i] =
            images == lh_null ? LH_UI_NINE_SLICE_NO_IMAGE : images[i];
    }
    lh_ui_nine_slice_set_inset_top(self, top);
    lh_ui_nine_slice_set_inset_right(self, right);
    lh_ui_nine_slice_set_inset_bottom(self, bottom);
    lh_ui_nine_slice_set_inset_left(self, left);
}

void
lh_ui_nine_slice_set_image(lh_ui_nine_slice_t *self, lh_ui_nine_slice_part_t part, lh_u16_t image)
{
    lh_u8_t slot = (lh_u8_t)part;
    if (slot >= LH_UI_NINE_SLICE_PART_COUNT || lh_ui_nine_slice_get_image(self, part) == image)
    {
        return;
    }
    lh_ui_nine_slice_get_images_mut(self)[slot] = image;
    lh_ui_object_invalidate(lh_ui_nine_slice_get_object_mut(self));
}

void
lh_ui_nine_slice_set_insets(lh_ui_nine_slice_t *self, lh_u8_t top, lh_u8_t right, lh_u8_t bottom,
                            lh_u8_t left)
{
    lh_u8_t old_top, old_right, old_bottom, old_left;
    lh_ui_nine_slice_get_insets(self, &old_top, &old_right, &old_bottom, &old_left);
    if (old_top == top && old_right == right && old_bottom == bottom && old_left == left)
    {
        return;
    }
    lh_ui_nine_slice_set_inset_top(self, top);
    lh_ui_nine_slice_set_inset_right(self, right);
    lh_ui_nine_slice_set_inset_bottom(self, bottom);
    lh_ui_nine_slice_set_inset_left(self, left);
    lh_ui_object_invalidate(lh_ui_nine_slice_get_object_mut(self));
}

void
lh_ui_nine_slice_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_math_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_nine_slice_t *self = (const lh_ui_nine_slice_t *)object;
    lh_u16_t width = lh_math_rect_get_width(bounds);
    lh_u16_t height = lh_math_rect_get_height(bounds);
    lh_u8_t inset_top, inset_right, inset_bottom, inset_left;
    lh_u16_t columns[3], rows[3];
    lh_s32_t x[3], y[3];

    (void)focused;
    if (width == 0 || height == 0)
    {
        return;
    }
    lh_ui_nine_slice_get_insets(self, &inset_top, &inset_right, &inset_bottom, &inset_left);
    columns[0] = inset_left > width ? width : inset_left;
    columns[2] = inset_right > width - columns[0] ? width - columns[0] : inset_right;
    columns[1] = width - columns[0] - columns[2];
    rows[0] = inset_top > height ? height : inset_top;
    rows[2] = inset_bottom > height - rows[0] ? height - rows[0] : inset_bottom;
    rows[1] = height - rows[0] - rows[2];
    x[0] = lh_math_rect_get_x(bounds);
    x[1] = x[0] + columns[0];
    x[2] = x[1] + columns[1];
    y[0] = lh_math_rect_get_y(bounds);
    y[1] = y[0] + rows[0];
    y[2] = y[1] + rows[1];

    for (lh_u8_t row = 0; row < 3; ++row)
    {
        if (rows[row] == 0 || y[row] > LH_S16_T_MAX)
        {
            continue;
        }
        for (lh_u8_t column = 0; column < 3; ++column)
        {
            lh_u8_t part = (lh_u8_t)(row * 3u + column);
            lh_u16_t image = lh_ui_nine_slice_get_image(self, (lh_ui_nine_slice_part_t)part);
            lh_math_rect_t patch;
            if (columns[column] == 0 || image == LH_UI_NINE_SLICE_NO_IMAGE ||
                x[column] > LH_S16_T_MAX)
            {
                continue;
            }
            lh_math_rect_init(&patch, (lh_s16_t)x[column], (lh_s16_t)y[row], columns[column],
                           rows[row]);
            lh_ui_painter_draw_image(painter, &patch, image);
        }
    }
}
