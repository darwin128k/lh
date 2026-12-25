#include <lh/core/draw/raster.h>

#include <lh/core/math.h>
#include <lh/core/null.h>
#include <lh/core/ptr.h>
#include <lh/core/util/return.h>

float
lh_draw_raster_edge_get_x0(const lh_draw_raster_edge_t *self)
{
    return self->x0;
}

lh_void
lh_draw_raster_edge_set_x0(lh_draw_raster_edge_t *self, float x0)
{
    self->x0 = x0;
}

float
lh_draw_raster_edge_get_y0(const lh_draw_raster_edge_t *self)
{
    return self->y0;
}

lh_void
lh_draw_raster_edge_set_y0(lh_draw_raster_edge_t *self, float y0)
{
    self->y0 = y0;
}

float
lh_draw_raster_edge_get_x1(const lh_draw_raster_edge_t *self)
{
    return self->x1;
}

lh_void
lh_draw_raster_edge_set_x1(lh_draw_raster_edge_t *self, float x1)
{
    self->x1 = x1;
}

float
lh_draw_raster_edge_get_y1(const lh_draw_raster_edge_t *self)
{
    return self->y1;
}

lh_void
lh_draw_raster_edge_set_y1(lh_draw_raster_edge_t *self, float y1)
{
    self->y1 = y1;
}

lh_void
lh_draw_raster_edge_init(lh_draw_raster_edge_t *self, float x0, float y0, float x1, float y1)
{
    lh_draw_raster_edge_set_x0(self, x0);
    lh_draw_raster_edge_set_y0(self, y0);
    lh_draw_raster_edge_set_x1(self, x1);
    lh_draw_raster_edge_set_y1(self, y1);
}

lh_bool_t
lh_draw_raster_flatten_quad(lh_draw_raster_edge_t *edges, lh_usize_t *edge_count,
                            lh_usize_t max_edges, float x0, float y0, float cx, float cy, float x1,
                            float y1, int segments)
{
    lh_return_if(lh_null_eq(edges) || lh_null_eq(edge_count) || segments <= 0, lh_bool_false);

    float px0 = x0;
    float py0 = y0;
    for (int k = 1; k <= segments; ++k)
    {
        const float t = lh_cast_static(float, k) / lh_cast_static(float, segments);
        const float u = 1.0f - t;
        const float qx = u * u * x0 + 2.0f * u * t * cx + t * t * x1;
        const float qy = u * u * y0 + 2.0f * u * t * cy + t * t * y1;
        lh_return_if(*edge_count >= max_edges, lh_bool_false);
        lh_draw_raster_edge_init(edges + *edge_count, px0, py0, qx, qy);
        ++(*edge_count);
        px0 = qx;
        py0 = qy;
    }
    return lh_bool_true;
}

lh_bool_t
lh_draw_raster_try_edges(const lh_draw_raster_edge_t *edges, lh_usize_t edge_count,
                         lh_memory_arena_t *arena, lh_s32_t *out_left, lh_s32_t *out_top,
                         lh_draw_mask_t *out_mask)
{
    lh_return_if(lh_null_eq(arena) || lh_null_eq(out_left) || lh_null_eq(out_top) ||
                     lh_null_eq(out_mask),
                 lh_bool_false);

    if (edge_count == 0U || lh_null_eq(edges))
    {
        *out_left = 0;
        *out_top = 0;
        lh_draw_mask_init(out_mask, lh_null, 0U, 0U, 0U);
        return lh_bool_true;
    }

    float min_x = lh_draw_raster_edge_get_x0(edges);
    float max_x = min_x;
    float min_y = lh_draw_raster_edge_get_y0(edges);
    float max_y = min_y;
    for (lh_usize_t i = 0U; i < edge_count; ++i)
    {
        const float x0 = lh_draw_raster_edge_get_x0(edges + i);
        const float y0 = lh_draw_raster_edge_get_y0(edges + i);
        const float x1 = lh_draw_raster_edge_get_x1(edges + i);
        const float y1 = lh_draw_raster_edge_get_y1(edges + i);
        min_x = lh_math_min(min_x, lh_math_min(x0, x1));
        max_x = lh_math_max(max_x, lh_math_max(x0, x1));
        min_y = lh_math_min(min_y, lh_math_min(y0, y1));
        max_y = lh_math_max(max_y, lh_math_max(y0, y1));
    }

    lh_s32_t ix0 = lh_cast_static(lh_s32_t, min_x);
    if (min_x < lh_cast_static(float, ix0))
    {
        --ix0;
    }
    lh_s32_t iy0 = lh_cast_static(lh_s32_t, min_y);
    if (min_y < lh_cast_static(float, iy0))
    {
        --iy0;
    }
    lh_s32_t ix1 = lh_cast_static(lh_s32_t, max_x);
    if (max_x > lh_cast_static(float, ix1))
    {
        ++ix1;
    }
    lh_s32_t iy1 = lh_cast_static(lh_s32_t, max_y);
    if (max_y > lh_cast_static(float, iy1))
    {
        ++iy1;
    }

    if (ix1 <= ix0 || iy1 <= iy0)
    {
        *out_left = 0;
        *out_top = 0;
        lh_draw_mask_init(out_mask, lh_null, 0U, 0U, 0U);
        return lh_bool_true;
    }

    const lh_u32_t w = lh_cast_static(lh_u32_t, ix1 - ix0);
    const lh_u32_t h = lh_cast_static(lh_u32_t, iy1 - iy0);
    lh_return_if(w > LH_DRAW_RASTER_SCAN_MAX, lh_bool_false);

    lh_byte_t *pixels = lh_ptr_rcast(
        lh_byte_t, lh_memory_arena_try_alloc(arena, lh_cast_static(lh_usize_t, w) * h));
    lh_return_if(lh_null_eq(pixels), lh_bool_false);

    float scan[LH_DRAW_RASTER_SCAN_MAX + 1U];
    for (lh_u32_t y = 0U; y < h; ++y)
    {
        const float ry0 = lh_cast_static(float, iy0 + lh_cast_static(lh_s32_t, y));
        const float ry1 = ry0 + 1.0f;
        for (lh_u32_t x = 0U; x <= w; ++x)
        {
            scan[x] = 0.0f;
        }

        for (lh_usize_t i = 0U; i < edge_count; ++i)
        {
            float ex0 = lh_draw_raster_edge_get_x0(edges + i) - lh_cast_static(float, ix0);
            float ey0 = lh_draw_raster_edge_get_y0(edges + i);
            float ex1 = lh_draw_raster_edge_get_x1(edges + i) - lh_cast_static(float, ix0);
            float ey1 = lh_draw_raster_edge_get_y1(edges + i);
            if (ey0 == ey1)
            {
                continue;
            }
            float dir = 1.0f;
            if (ey0 > ey1)
            {
                float tx = ex0;
                float ty = ey0;
                ex0 = ex1;
                ey0 = ey1;
                ex1 = tx;
                ey1 = ty;
                dir = -1.0f;
            }
            if (ey1 <= ry0 || ey0 >= ry1)
            {
                continue;
            }
            const float inv_dy = 1.0f / (ey1 - ey0);
            const float sy0 = (ey0 < ry0) ? ry0 : ey0;
            const float sy1 = (ey1 > ry1) ? ry1 : ey1;
            const float sx0 = ex0 + (ex1 - ex0) * ((sy0 - ey0) * inv_dy);
            const float sx1 = ex0 + (ex1 - ex0) * ((sy1 - ey0) * inv_dy);
            const float dy = sy1 - sy0;
            const float xm = 0.5f * (sx0 + sx1);
            lh_s32_t col = lh_cast_static(lh_s32_t, xm);
            if (xm < lh_cast_static(float, col))
            {
                --col;
            }
            if (col < 0)
            {
                scan[0] += dir * dy;
            }
            else if (lh_cast_static(lh_u32_t, col) < w)
            {
                const float fx = xm - lh_cast_static(float, col);
                const lh_u32_t ucol = lh_cast_static(lh_u32_t, col);
                scan[ucol] += dir * dy * (1.0f - fx);
                scan[ucol + 1U] += dir * dy * fx;
            }
        }

        float sum = 0.0f;
        lh_byte_t *dst_row = pixels + lh_cast_static(lh_usize_t, y) * w;
        for (lh_u32_t x = 0U; x < w; ++x)
        {
            sum += scan[x];
            float cov = (sum < 0.0f) ? -sum : sum;
            if (cov > 1.0f)
            {
                cov = 1.0f;
            }
            dst_row[x] = lh_cast_static(lh_byte_t, cov * 255.0f + 0.5f);
        }
    }

    *out_left = ix0;
    *out_top = iy0;
    lh_draw_mask_init(out_mask, pixels, w, h, w);
    return lh_bool_true;
}
