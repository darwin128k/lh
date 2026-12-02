/** @file rect.c @brief Pixel-space rectangle operations. */

#include <lh/ui/rect.h>

lh_s16_t
lh_ui_rect_get_x(const lh_ui_rect_t *self)
{
    return self->x;
}

lh_s16_t
lh_ui_rect_get_y(const lh_ui_rect_t *self)
{
    return self->y;
}

lh_u16_t
lh_ui_rect_get_width(const lh_ui_rect_t *self)
{
    return self->width;
}

lh_u16_t
lh_ui_rect_get_height(const lh_ui_rect_t *self)
{
    return self->height;
}

void
lh_ui_rect_set_x(lh_ui_rect_t *self, lh_s16_t x)
{
    self->x = x;
}

void
lh_ui_rect_set_y(lh_ui_rect_t *self, lh_s16_t y)
{
    self->y = y;
}

void
lh_ui_rect_set_width(lh_ui_rect_t *self, lh_u16_t width)
{
    self->width = width;
}

void
lh_ui_rect_set_height(lh_ui_rect_t *self, lh_u16_t height)
{
    self->height = height;
}

void
lh_ui_rect_set(lh_ui_rect_t *self, lh_s16_t x, lh_s16_t y, lh_u16_t width, lh_u16_t height)
{
    lh_ui_rect_set_x(self, x);
    lh_ui_rect_set_y(self, y);
    lh_ui_rect_set_width(self, width);
    lh_ui_rect_set_height(self, height);
}

lh_bool_t
lh_ui_rect_is_empty(const lh_ui_rect_t *self)
{
    return (lh_bool_t)(lh_ui_rect_get_width(self) == 0 || lh_ui_rect_get_height(self) == 0);
}

void
lh_ui_rect_union(lh_ui_rect_t *out, const lh_ui_rect_t *a, const lh_ui_rect_t *b)
{
    lh_s32_t ax = lh_ui_rect_get_x(a), ay = lh_ui_rect_get_y(a);
    lh_s32_t bx = lh_ui_rect_get_x(b), by = lh_ui_rect_get_y(b);
    lh_s32_t left = ax < bx ? ax : bx;
    lh_s32_t top = ay < by ? ay : by;
    lh_s32_t ar = ax + lh_ui_rect_get_width(a);
    lh_s32_t br = bx + lh_ui_rect_get_width(b);
    lh_s32_t ab = ay + lh_ui_rect_get_height(a);
    lh_s32_t bb = by + lh_ui_rect_get_height(b);
    lh_s32_t right = ar > br ? ar : br;
    lh_s32_t bottom = ab > bb ? ab : bb;
    lh_ui_rect_set(out, (lh_s16_t)left, (lh_s16_t)top, (lh_u16_t)(right - left),
                   (lh_u16_t)(bottom - top));
}

lh_bool_t
lh_ui_rect_intersect(lh_ui_rect_t *out, const lh_ui_rect_t *a, const lh_ui_rect_t *b)
{
    lh_s16_t ax = lh_ui_rect_get_x(a), ay = lh_ui_rect_get_y(a);
    lh_s16_t bx = lh_ui_rect_get_x(b), by = lh_ui_rect_get_y(b);
    lh_s16_t left = ax > bx ? ax : bx;
    lh_s16_t top = ay > by ? ay : by;
    lh_u16_t aw = lh_ui_rect_get_width(a), ah = lh_ui_rect_get_height(a);
    lh_u16_t bw = lh_ui_rect_get_width(b), bh = lh_ui_rect_get_height(b);

    /* The distance from either origin to the intersection origin is
       nonnegative and fits in 16 unsigned bits, even across zero. */
    lh_u16_t dx_a = (lh_u16_t)((lh_u16_t)left - (lh_u16_t)ax);
    lh_u16_t dx_b = (lh_u16_t)((lh_u16_t)left - (lh_u16_t)bx);
    lh_u16_t dy_a = (lh_u16_t)((lh_u16_t)top - (lh_u16_t)ay);
    lh_u16_t dy_b = (lh_u16_t)((lh_u16_t)top - (lh_u16_t)by);
    if (dx_a >= aw || dx_b >= bw || dy_a >= ah || dy_b >= bh)
    {
        lh_ui_rect_set(out, left, top, 0, 0);
        return lh_bool_false;
    }
    aw -= dx_a;
    bw -= dx_b;
    ah -= dy_a;
    bh -= dy_b;
    lh_ui_rect_set(out, left, top, aw < bw ? aw : bw, ah < bh ? ah : bh);
    return lh_bool_true;
}
