/**
 * @file occlusion.c
 * @brief Draw the fills of a frame without the pixels later fills cover.
 */

#include <lh/core/draw/occlusion.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/draw/color.h>
#include <lh/core/memory.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_draw_occlusion_is_more_than_half_of(const lh_math_rect_t *taken, const lh_math_rect_t *whole)
{
    lh_return_if(lh_math_rect_is_empty(taken) || lh_math_rect_is_empty(whole), lh_bool_false);
    /* The areas are compared in a type twice as wide as a scalar, so no
       rectangle a screen can hold overflows them. */
    const lh_ullong_t taken_area = lh_cast_static(lh_ullong_t, lh_math_rect_get_width(taken)) *
                                   lh_cast_static(lh_ullong_t, lh_math_rect_get_height(taken));
    const lh_ullong_t whole_area = lh_cast_static(lh_ullong_t, lh_math_rect_get_width(whole)) *
                                   lh_cast_static(lh_ullong_t, lh_math_rect_get_height(whole));
    return taken_area * 2U > whole_area;
}

lh_usize_t
lh_draw_occlusion_get_visible(const lh_draw_fill_t *fills, lh_usize_t count, lh_usize_t index,
                              lh_math_rect_t *out, lh_usize_t capacity)
{
    lh_return_if(index >= count || capacity == 0U, 0U);
    const lh_math_rect_t *rect = lh_draw_fill_get_rect(lh_addr_of(fills[index]));
    lh_return_if(lh_math_rect_is_empty(rect), 0U);
    lh_usize_t parts = 1U;
    lh_math_rect_copy(rect, out);
    for (lh_usize_t later = index + 1U; later < count && parts > 0U; ++later)
    {
        const lh_draw_fill_t *fill = lh_addr_of(fills[later]);
        if (!lh_draw_color_is_opaque(lh_draw_fill_get_color(fill)))
        {
            continue;
        }
        const lh_math_rect_t *cover = lh_draw_fill_get_rect(fill);
        lh_math_rect_t overlap;
        /* A cover that takes too little of the fill is not applied: the cut
           would cost more rows than the pixels it saves. */
        if (!lh_math_rect_try_get_intersection(rect, cover, lh_addr_of(overlap)) ||
            !lh_draw_occlusion_is_more_than_half_of(lh_addr_of(overlap), rect))
        {
            continue;
        }
        /* Every part is cut by `cover`, the parts from the last to the first:
           the pieces of a part are written above it, where nothing unread is
           left. A part that stays whole (no room for the cut) or is left alone
           (the cover misses it) takes one place, and a part the cover hides
           completely is gone. The parts end at the top of the room, and are
           brought down to its start once, after the cover. */
        lh_usize_t top = capacity;
        for (lh_usize_t part = parts; part > 0U; --part)
        {
            lh_math_rect_t whole;

            lh_math_rect_copy(lh_addr_of(out[part - 1U]), lh_addr_of(whole));
            lh_math_rect_t rest[LH_MATH_RECT_DIFFERENCE_CAPACITY];

            const lh_usize_t rest_count =
                lh_math_rect_get_difference(lh_addr_of(whole), cover, lh_addr_of(rest[0]));
            /* Room for this part's pieces and for every part before it, which
               then has to stay whole. */
            const lh_usize_t room = top - (part - 1U);
            if (rest_count > room)
            {
                --top;
                lh_math_rect_copy(lh_addr_of(whole), lh_addr_of(out[top]));
                continue;
            }
            top -= rest_count;
            for (lh_usize_t piece = 0U; piece < rest_count; ++piece)
            {
                lh_math_rect_copy(lh_addr_of(rest[piece]), lh_addr_of(out[top + piece]));
            }
        }
        parts = capacity - top;
        if (top > 0U && parts > 0U)
        {
            lh_memory_std_move(out, lh_addr_of(out[top]), parts * sizeof(lh_math_rect_t));
        }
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
