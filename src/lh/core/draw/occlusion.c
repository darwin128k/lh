/**
 * @file occlusion.c
 * @brief Draw the fills of a frame without the pixels later fills cover.
 */

#include <lh/core/draw/occlusion.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/bit.h>
#include <lh/core/draw/color.h>
#include <lh/core/memory.h>
#include <lh/core/numeric/fixed/limits.h>
#include <lh/core/numeric/mul.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_draw_occlusion_is_more_than_half_of(const lh_math_rect_t *taken, const lh_math_rect_t *whole)
{
    const lh_math_scalar_t tw = lh_math_rect_get_width(taken);
    const lh_math_scalar_t th = lh_math_rect_get_height(taken);
    const lh_math_scalar_t ww = lh_math_rect_get_width(whole);
    const lh_math_scalar_t wh = lh_math_rect_get_height(whole);
    lh_return_if(tw <= 0 || th <= 0 || ww <= 0 || wh <= 0, lh_bool_false);
    if (tw <= LH_U16_T_MAX && th <= LH_U16_T_MAX && ww <= LH_U16_T_MAX && wh <= LH_U16_T_MAX)
    {
        const lh_u32_t taken_area =
            lh_numeric_mul_u16_full(lh_cast_static(lh_u16_t, tw), lh_cast_static(lh_u16_t, th));
        const lh_u32_t whole_area =
            lh_numeric_mul_u16_full(lh_cast_static(lh_u16_t, ww), lh_cast_static(lh_u16_t, wh));
        return taken_area > lh_bit_shr(whole_area, 1U);
    }
    /* The areas are compared in a type twice as wide as a scalar, so no
       rectangle a screen can hold overflows them. */
    const lh_ullong_t taken_area =
        lh_cast_static(lh_ullong_t, tw) * lh_cast_static(lh_ullong_t, th);
    const lh_ullong_t whole_area =
        lh_cast_static(lh_ullong_t, ww) * lh_cast_static(lh_ullong_t, wh);
    return taken_area > lh_bit_shr(whole_area, 1U);
}

lh_usize_t
lh_draw_occlusion_cut_by(lh_math_rect_t *parts, lh_usize_t count, lh_usize_t capacity,
                         const lh_math_rect_t *cover)
{
    lh_return_if(count == 0U || capacity == 0U, 0U);
    lh_usize_t top = capacity;
    for (lh_usize_t part = count; part > 0U; --part)
    {
        const lh_math_rect_t *current = lh_addr_of(parts[part - 1U]);
        if (!lh_math_rect_intersects(current, cover))
        {
            --top;
            if (top != part - 1U)
            {
                lh_math_rect_copy(current, lh_addr_of(parts[top]));
            }
            continue;
        }
        lh_math_rect_t whole;
        lh_math_rect_copy(current, lh_addr_of(whole));
        lh_math_rect_t rest[LH_MATH_RECT_DIFFERENCE_CAPACITY];
        const lh_usize_t rest_count =
            lh_math_rect_get_difference(lh_addr_of(whole), cover, lh_addr_of(rest[0]));
        /* Room for this part's pieces and for every part before it, which
           then has to stay whole. */
        const lh_usize_t room = top - (part - 1U);
        if (rest_count > room)
        {
            --top;
            lh_math_rect_copy(lh_addr_of(whole), lh_addr_of(parts[top]));
            continue;
        }
        top -= rest_count;
        for (lh_usize_t piece = 0U; piece < rest_count; ++piece)
        {
            lh_math_rect_copy(lh_addr_of(rest[piece]), lh_addr_of(parts[top + piece]));
        }
    }
    const lh_usize_t next_count = capacity - top;
    if (top > 0U && next_count > 0U)
    {
        lh_memory_std_move(parts, lh_addr_of(parts[top]), next_count * sizeof(lh_math_rect_t));
    }
    return next_count;
}

lh_usize_t
lh_draw_occlusion_get_visible(const lh_draw_fill_t *fills, lh_usize_t count, lh_usize_t index,
                              lh_math_rect_t *out, lh_usize_t capacity)
{
    lh_return_if(index >= count || capacity == 0U, 0U);
    const lh_math_rect_t *rect = lh_draw_fill_get_rect(lh_addr_of(fills[index]));
    const lh_math_scalar_t rw = lh_math_rect_get_width(rect);
    const lh_math_scalar_t rh = lh_math_rect_get_height(rect);
    lh_return_if(rw <= 0 || rh <= 0, 0U);
    lh_usize_t parts = 1U;
    lh_math_rect_copy(rect, out);

    const lh_math_scalar_t rx0 = lh_math_rect_get_x(rect);
    const lh_math_scalar_t ry0 = lh_math_rect_get_y(rect);
    const lh_math_scalar_t rx1 = rx0 + rw;
    const lh_math_scalar_t ry1 = ry0 + rh;
    const lh_bool_t fits_u16 = (rw <= LH_U16_T_MAX && rh <= LH_U16_T_MAX);
    const lh_u32_t half_u32 =
        fits_u16 ? lh_bit_shr(lh_numeric_mul_u16_full(lh_cast_static(lh_u16_t, rw),
                                                      lh_cast_static(lh_u16_t, rh)),
                              1U)
                 : 0U;

    for (lh_usize_t later = index + 1U; later < count && parts > 0U; ++later)
    {
        const lh_draw_fill_t *fill = lh_addr_of(fills[later]);
        if (!lh_draw_color_is_opaque(lh_draw_fill_get_color(fill)))
        {
            continue;
        }
        const lh_math_rect_t *cover = lh_draw_fill_get_rect(fill);
        const lh_math_scalar_t cw = lh_math_rect_get_width(cover);
        const lh_math_scalar_t ch = lh_math_rect_get_height(cover);
        if (cw <= 0 || ch <= 0)
        {
            continue;
        }
        const lh_math_scalar_t cx0 = lh_math_rect_get_x(cover);
        const lh_math_scalar_t cx1 = cx0 + cw;
        if (cx0 >= rx1 || cx1 <= rx0)
        {
            continue;
        }
        const lh_math_scalar_t cy0 = lh_math_rect_get_y(cover);
        const lh_math_scalar_t cy1 = cy0 + ch;
        if (cy0 >= ry1 || cy1 <= ry0)
        {
            continue;
        }
        const lh_math_scalar_t ow = lh_math_min(rx1, cx1) - lh_math_max(rx0, cx0);
        const lh_math_scalar_t oh = lh_math_min(ry1, cy1) - lh_math_max(ry0, cy0);
        if (fits_u16)
        {
            if (lh_numeric_mul_u16_full(lh_cast_static(lh_u16_t, ow),
                                        lh_cast_static(lh_u16_t, oh)) <= half_u32)
            {
                continue;
            }
        }
        else
        {
            const lh_ullong_t taken =
                lh_cast_static(lh_ullong_t, ow) * lh_cast_static(lh_ullong_t, oh);
            const lh_ullong_t whole =
                lh_cast_static(lh_ullong_t, rw) * lh_cast_static(lh_ullong_t, rh);
            if (taken <= lh_bit_shr(whole, 1U))
            {
                continue;
            }
        }
        parts = lh_draw_occlusion_cut_by(out, parts, capacity, cover);
    }
    return parts;
}

lh_bool_t
lh_draw_occlusion_try_play(const lh_draw_backend_t *backend, lh_ptr context,
                           const lh_draw_fill_t *fills, lh_usize_t count, lh_math_rect_t *parts,
                           lh_usize_t capacity)
{
    lh_return_ifn(lh_draw_backend_is_complete(backend), lh_bool_false);
    lh_return_if(count > 0U && capacity == 0U, lh_bool_false);
    for (lh_usize_t index = 0U; index < count; ++index)
    {
        const lh_draw_fill_t *fill = lh_addr_of(fills[index]);
        const lh_usize_t visible =
            lh_draw_occlusion_get_visible(fills, count, index, parts, capacity);
        for (lh_usize_t part = 0U; part < visible; ++part)
        {
            lh_draw_backend_fill_rect(backend, context, lh_addr_of(parts[part]),
                                      lh_draw_fill_get_color(fill));
        }
    }
    return lh_bool_true;
}

lh_void
lh_draw_occlusion_play(const lh_draw_backend_t *backend, lh_ptr context,
                       const lh_draw_fill_t *fills, lh_usize_t count, lh_math_rect_t *parts,
                       lh_usize_t capacity)
{
    lh_runtime_check_ifn(
        lh_draw_occlusion_try_play(backend, context, fills, count, parts, capacity),
        lh_runtime_error_code_not_accepted);
}
