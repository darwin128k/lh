/**
 * @file backend.c
 * @brief The contract under the machine: one slot per primitive.
 */

#include <lh/core/draw/backend.h>

#include <lh/core/assert/runtime.h>

lh_draw_backend_begin_fn *
lh_draw_backend_get_begin(const lh_draw_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->begin;
}

lh_void
lh_draw_backend_set_begin(lh_draw_backend_t *self, lh_draw_backend_begin_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->begin = fn;
}

lh_draw_backend_fill_rect_fn *
lh_draw_backend_get_fill_rect(const lh_draw_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->fill_rect;
}

lh_void
lh_draw_backend_set_fill_rect(lh_draw_backend_t *self, lh_draw_backend_fill_rect_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->fill_rect = fn;
}

lh_draw_backend_blit_fn *
lh_draw_backend_get_blit(const lh_draw_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->blit;
}

lh_void
lh_draw_backend_set_blit(lh_draw_backend_t *self, lh_draw_backend_blit_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->blit = fn;
}

lh_draw_backend_blit_mask_fn *
lh_draw_backend_get_blit_mask(const lh_draw_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->blit_mask;
}

lh_void
lh_draw_backend_set_blit_mask(lh_draw_backend_t *self, lh_draw_backend_blit_mask_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->blit_mask = fn;
}

lh_draw_backend_fill_round_fn *
lh_draw_backend_get_fill_round(const lh_draw_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->fill_round;
}

lh_void
lh_draw_backend_set_fill_round(lh_draw_backend_t *self, lh_draw_backend_fill_round_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->fill_round = fn;
}

lh_draw_backend_border_fn *
lh_draw_backend_get_border(const lh_draw_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->border;
}

lh_void
lh_draw_backend_set_border(lh_draw_backend_t *self, lh_draw_backend_border_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->border = fn;
}

lh_draw_backend_end_fn *
lh_draw_backend_get_end(const lh_draw_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->end;
}

lh_void
lh_draw_backend_set_end(lh_draw_backend_t *self, lh_draw_backend_end_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->end = fn;
}

lh_void
lh_draw_backend_init(lh_draw_backend_t *self)
{
    lh_draw_backend_set_begin(self, lh_null);
    lh_draw_backend_set_fill_rect(self, lh_null);
    lh_draw_backend_set_blit(self, lh_null);
    lh_draw_backend_set_blit_mask(self, lh_null);
    lh_draw_backend_set_fill_round(self, lh_null);
    lh_draw_backend_set_border(self, lh_null);
    lh_draw_backend_set_end(self, lh_null);
}

lh_bool_t
lh_draw_backend_is_complete(const lh_draw_backend_t *self)
{
    return lh_null_ne(lh_ptr_rcast(lh_void, lh_draw_backend_get_fill_rect(self)));
}

lh_void
lh_draw_backend_begin(const lh_draw_backend_t *self, lh_ptr context, const lh_math_rect_t *damage)
{
    lh_draw_backend_begin_fn *begin = lh_draw_backend_get_begin(self);
    if (lh_null_ne(lh_ptr_rcast(lh_void, begin)))
    {
        begin(context, damage);
    }
}

lh_void
lh_draw_backend_fill_rect(const lh_draw_backend_t *self, lh_ptr context, const lh_math_rect_t *rect,
                          lh_u32_t color)
{
    lh_draw_backend_get_fill_rect(self)(context, rect, color);
}

lh_void
lh_draw_backend_blit(const lh_draw_backend_t *self, lh_ptr context, const lh_draw_image_t *image,
                     const lh_math_rect_t *src, const lh_math_rect_t *dst)
{
    lh_draw_backend_blit_fn *blit = lh_draw_backend_get_blit(self);
    if (lh_null_ne(lh_ptr_rcast(lh_void, blit)))
    {
        blit(context, image, src, dst);
    }
}

lh_void
lh_draw_backend_blit_mask(const lh_draw_backend_t *self, lh_ptr context, const lh_draw_mask_t *mask,
                          const lh_math_rect_t *src, const lh_math_rect_t *dst, lh_u32_t color)
{
    lh_draw_backend_blit_mask_fn *blit_mask = lh_draw_backend_get_blit_mask(self);
    if (lh_null_ne(lh_ptr_rcast(lh_void, blit_mask)))
    {
        blit_mask(context, mask, src, dst, color);
    }
}

lh_void
lh_draw_backend_fill_round(const lh_draw_backend_t *self, lh_ptr context,
                           const lh_math_rect_t *rect, const lh_math_rect_t *clip, lh_u16_t radius,
                           lh_u32_t color)
{
    lh_draw_backend_fill_round_fn *fill_round = lh_draw_backend_get_fill_round(self);
    if (lh_null_ne(lh_ptr_rcast(lh_void, fill_round)))
    {
        fill_round(context, rect, clip, radius, color);
        return;
    }
    lh_draw_backend_fill_rect(self, context, clip, color);
}

lh_void
lh_draw_backend_border(const lh_draw_backend_t *self, lh_ptr context, const lh_math_rect_t *rect,
                       const lh_math_rect_t *clip, lh_u16_t thickness, lh_u32_t color)
{
    lh_draw_backend_border_fn *border = lh_draw_backend_get_border(self);
    if (lh_null_ne(lh_ptr_rcast(lh_void, border)))
    {
        border(context, rect, clip, thickness, color);
        return;
    }

    if (thickness == 0U)
    {
        return;
    }

    const lh_math_scalar_t x = lh_math_rect_get_x(rect);
    const lh_math_scalar_t y = lh_math_rect_get_y(rect);
    const lh_math_scalar_t w = lh_math_rect_get_width(rect);
    const lh_math_scalar_t h = lh_math_rect_get_height(rect);
    if (w <= 0 || h <= 0)
    {
        return;
    }

    const lh_math_scalar_t t = lh_cast_static(lh_math_scalar_t, thickness);
    const lh_math_scalar_t top_h = (t < h) ? t : h;
    lh_math_rect_t strip;
    lh_math_rect_t cut;

    lh_math_rect_init(lh_addr_of(strip), x, y, w, top_h);
    if (lh_math_rect_try_get_intersection(lh_addr_of(strip), clip, lh_addr_of(cut)))
    {
        lh_draw_backend_fill_rect(self, context, lh_addr_of(cut), color);
    }

    const lh_math_scalar_t rem_h = h - top_h;
    if (rem_h <= 0)
    {
        return;
    }

    const lh_math_scalar_t bot_h = (t < rem_h) ? t : rem_h;
    lh_math_rect_init(lh_addr_of(strip), x, y + h - bot_h, w, bot_h);
    if (lh_math_rect_try_get_intersection(lh_addr_of(strip), clip, lh_addr_of(cut)))
    {
        lh_draw_backend_fill_rect(self, context, lh_addr_of(cut), color);
    }

    const lh_math_scalar_t mid_h = rem_h - bot_h;
    if (mid_h <= 0)
    {
        return;
    }

    const lh_math_scalar_t left_w = (t < w) ? t : w;
    lh_math_rect_init(lh_addr_of(strip), x, y + top_h, left_w, mid_h);
    if (lh_math_rect_try_get_intersection(lh_addr_of(strip), clip, lh_addr_of(cut)))
    {
        lh_draw_backend_fill_rect(self, context, lh_addr_of(cut), color);
    }

    const lh_math_scalar_t rem_w = w - left_w;
    if (rem_w <= 0)
    {
        return;
    }

    const lh_math_scalar_t right_w = (t < rem_w) ? t : rem_w;
    lh_math_rect_init(lh_addr_of(strip), x + w - right_w, y + top_h, right_w, mid_h);
    if (lh_math_rect_try_get_intersection(lh_addr_of(strip), clip, lh_addr_of(cut)))
    {
        lh_draw_backend_fill_rect(self, context, lh_addr_of(cut), color);
    }
}

lh_void
lh_draw_backend_end(const lh_draw_backend_t *self, lh_ptr context)
{
    lh_draw_backend_end_fn *end = lh_draw_backend_get_end(self);
    if (lh_null_ne(lh_ptr_rcast(lh_void, end)))
    {
        end(context);
    }
}
