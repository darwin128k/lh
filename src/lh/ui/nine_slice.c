/** @file nine_slice.c @brief Backend-neutral nine-part image frame. */

#include <lh/ui/nine_slice.h>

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
lh_ui_nine_slice_get_object(lh_ui_nine_slice_t *self)
{
    return &self->object;
}

lh_u16_t
lh_ui_nine_slice_get_image(const lh_ui_nine_slice_t *self, lh_ui_nine_slice_part_t part)
{
    if ((lh_u8_t)part >= LH_UI_NINE_SLICE_PART_COUNT)
    {
        return LH_UI_NINE_SLICE_NO_IMAGE;
    }
    return self->images[(lh_u8_t)part];
}

void
lh_ui_nine_slice_get_insets(const lh_ui_nine_slice_t *self, lh_u8_t *top, lh_u8_t *right,
                            lh_u8_t *bottom, lh_u8_t *left)
{
    if (top != lh_null)
    {
        *top = self->inset_top;
    }
    if (right != lh_null)
    {
        *right = self->inset_right;
    }
    if (bottom != lh_null)
    {
        *bottom = self->inset_bottom;
    }
    if (left != lh_null)
    {
        *left = self->inset_left;
    }
}

void
lh_ui_nine_slice_init(lh_ui_nine_slice_t *self, const lh_ui_rect_t *bounds, const lh_u16_t *images,
                      lh_u8_t top, lh_u8_t right, lh_u8_t bottom, lh_u8_t left)
{
    lh_ui_object_init(&self->object, bounds);
    lh_ui_object_set_class(&self->object, &lh_ui_nine_slice_class);
    for (lh_u8_t i = 0; i < LH_UI_NINE_SLICE_PART_COUNT; ++i)
    {
        self->images[i] = images == lh_null ? LH_UI_NINE_SLICE_NO_IMAGE : images[i];
    }
    self->inset_top = top;
    self->inset_right = right;
    self->inset_bottom = bottom;
    self->inset_left = left;
}

void
lh_ui_nine_slice_set_image(lh_ui_nine_slice_t *self, lh_ui_nine_slice_part_t part, lh_u16_t image)
{
    lh_u8_t slot = (lh_u8_t)part;
    if (slot >= LH_UI_NINE_SLICE_PART_COUNT || lh_ui_nine_slice_get_image(self, part) == image)
    {
        return;
    }
    self->images[slot] = image;
    lh_ui_object_invalidate(&self->object);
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
    self->inset_top = top;
    self->inset_right = right;
    self->inset_bottom = bottom;
    self->inset_left = left;
    lh_ui_object_invalidate(&self->object);
}

void
lh_ui_nine_slice_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_ui_rect_t *bounds, lh_bool_t focused)
{
    const lh_ui_nine_slice_t *self = (const lh_ui_nine_slice_t *)object;
    lh_u16_t width = lh_ui_rect_get_width(bounds);
    lh_u16_t height = lh_ui_rect_get_height(bounds);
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
    x[0] = lh_ui_rect_get_x(bounds);
    x[1] = x[0] + columns[0];
    x[2] = x[1] + columns[1];
    y[0] = lh_ui_rect_get_y(bounds);
    y[1] = y[0] + rows[0];
    y[2] = y[1] + rows[1];

    for (lh_u8_t row = 0; row < 3; ++row)
    {
        if (rows[row] == 0 || y[row] > 32767L)
        {
            continue;
        }
        for (lh_u8_t column = 0; column < 3; ++column)
        {
            lh_u8_t part = (lh_u8_t)(row * 3u + column);
            lh_u16_t image = lh_ui_nine_slice_get_image(self, (lh_ui_nine_slice_part_t)part);
            lh_ui_rect_t patch;
            if (columns[column] == 0 || image == LH_UI_NINE_SLICE_NO_IMAGE || x[column] > 32767L)
            {
                continue;
            }
            lh_ui_rect_set(&patch, (lh_s16_t)x[column], (lh_s16_t)y[row], columns[column],
                           rows[row]);
            lh_ui_painter_draw_image(painter, &patch, image);
        }
    }
}
