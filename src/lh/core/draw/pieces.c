/**
 * @file pieces.c
 * @brief Play a display list over a damaged region one piece at a time.
 */

#include <lh/core/draw/pieces.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/interval.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_draw_pieces_try_get_region(const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                              const lh_math_size_t *cell, lh_math_rect_t *out)
{
    lh_math_rect_t cut;
    lh_return_ifn(lh_math_rect_try_get_intersection(damage, screen, lh_addr_of(cut)),
                  lh_bool_false);
    lh_draw_rect_round_out(lh_addr_of(cut), cell, out);
    return lh_bool_true;
}

lh_void
lh_draw_pieces_get_first(const lh_math_rect_t *region, const lh_math_size_t *piece,
                         lh_math_rect_t *whole)
{
    /* The whole pieces that cover the region start at its corner, rounded
       out to the grid of pieces. */
    lh_math_rect_t outer;
    lh_draw_rect_round_out(region, piece, lh_addr_of(outer));
    lh_math_rect_init(whole, lh_math_rect_get_x(lh_addr_of(outer)),
                      lh_math_rect_get_y(lh_addr_of(outer)), lh_math_size_get_width(piece),
                      lh_math_size_get_height(piece));
}

lh_bool_t
lh_draw_pieces_try_get_next(const lh_math_rect_t *region, const lh_math_rect_t *first,
                            lh_math_rect_t *whole)
{
    const lh_math_scalar_t x = lh_math_rect_get_x(whole) + lh_math_rect_get_width(first);
    if (x < lh_math_rect_get_x(region) + lh_math_rect_get_width(region))
    {
        lh_math_rect_set_x(whole, x);
        return lh_bool_true;
    }
    lh_math_rect_set_x(whole, lh_math_rect_get_x(first));
    lh_math_rect_set_y(whole, lh_math_rect_get_y(whole) + lh_math_rect_get_height(first));
    return lh_cast_static(lh_bool_t,
                          lh_math_rect_get_y(whole) <
                              lh_math_rect_get_y(region) + lh_math_rect_get_height(region));
}

lh_bool_t
lh_draw_pieces_try_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                        const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                        const lh_math_size_t *cell, const lh_math_size_t *piece)
{
    lh_math_rect_t region;
    lh_return_ifn(lh_draw_pieces_try_get_region(screen, damage, cell, lh_addr_of(region)),
                  lh_bool_true);
    lh_math_rect_t first;
    lh_draw_pieces_get_first(lh_addr_of(region), piece, lh_addr_of(first));
    lh_math_rect_t whole = first;
    do
    {
        lh_math_rect_t part;
        lh_math_rect_intersection(lh_addr_of(whole), lh_addr_of(region), lh_addr_of(part));
        lh_return_ifn(lh_draw_machine_try_play(self, data, size, lh_addr_of(part)), lh_bool_false);
    } while (lh_draw_pieces_try_get_next(lh_addr_of(region), lh_addr_of(first), lh_addr_of(whole)));
    return lh_bool_true;
}

lh_bool_t
lh_draw_pieces_try_play_fills(const lh_draw_backend_t *backend, lh_ptr context,
                              const lh_draw_fill_t *fills, lh_usize_t count,
                              const lh_math_rect_t *region, const lh_math_size_t *piece,
                              lh_array_t *band)
{
    lh_return_ifn(lh_draw_backend_is_complete(backend), lh_bool_false);
    lh_return_if(lh_math_rect_is_empty(region), lh_bool_true);
    lh_math_rect_t first;
    lh_draw_pieces_get_first(region, piece, lh_addr_of(first));
    const lh_math_scalar_t region_left = lh_math_rect_get_x(region);
    const lh_math_scalar_t region_top = lh_math_rect_get_y(region);
    const lh_math_scalar_t region_width = lh_math_rect_get_width(region);
    const lh_math_scalar_t region_right = region_left + region_width;
    const lh_math_scalar_t region_bottom = region_top + lh_math_rect_get_height(region);
    const lh_math_scalar_t first_left = lh_math_rect_get_x(lh_addr_of(first));
    const lh_math_scalar_t first_top = lh_math_rect_get_y(lh_addr_of(first));
    const lh_math_scalar_t piece_height = lh_math_rect_get_height(lh_addr_of(first));
    if (first_left <= region_left &&
        first_left + lh_math_rect_get_width(lh_addr_of(first)) >= region_right)
    {
        if (first_top <= region_top && first_top + piece_height >= region_bottom)
        {
            lh_draw_backend_begin(backend, context, region);
            for (lh_usize_t i = 0U; i < count; ++i)
            {
                const lh_draw_fill_t *fill = lh_addr_of(fills[i]);
                lh_math_rect_t cut;
                if (lh_math_rect_try_get_intersection(lh_draw_fill_get_rect(fill), region,
                                                      lh_addr_of(cut)))
                {
                    lh_draw_backend_fill_rect(backend, context, lh_addr_of(cut),
                                              lh_draw_fill_get_color(fill));
                }
            }
            lh_draw_backend_end(backend, context);
            return lh_bool_true;
        }
        for (lh_math_scalar_t row_y = first_top; row_y < region_bottom; row_y += piece_height)
        {
            const lh_math_scalar_t part_top = lh_math_max(row_y, region_top);
            const lh_math_scalar_t part_bottom = lh_math_min(row_y + piece_height, region_bottom);
            lh_math_rect_t part;
            lh_math_rect_init(lh_addr_of(part), region_left, part_top, region_width,
                              part_bottom - part_top);
            lh_draw_backend_begin(backend, context, lh_addr_of(part));
            for (lh_usize_t i = 0U; i < count; ++i)
            {
                const lh_draw_fill_t *fill = lh_addr_of(fills[i]);
                const lh_math_rect_t *rect = lh_draw_fill_get_rect(fill);
                const lh_math_scalar_t y = lh_math_rect_get_y(rect);
                const lh_math_scalar_t h = lh_math_rect_get_height(rect);
                if (h <= 0 || y >= part_bottom || y + h <= part_top)
                {
                    continue;
                }
                const lh_math_scalar_t x = lh_math_rect_get_x(rect);
                const lh_math_scalar_t w = lh_math_rect_get_width(rect);
                if (w <= 0 || x >= region_right || x + w <= region_left)
                {
                    continue;
                }
                const lh_math_scalar_t cut_x = lh_math_max(x, region_left);
                const lh_math_scalar_t cut_y = lh_math_max(y, part_top);
                const lh_math_scalar_t cut_r = lh_math_min(x + w, region_right);
                const lh_math_scalar_t cut_b = lh_math_min(y + h, part_bottom);
                lh_math_rect_t cut;
                lh_math_rect_init(lh_addr_of(cut), cut_x, cut_y, cut_r - cut_x, cut_b - cut_y);
                lh_draw_backend_fill_rect(backend, context, lh_addr_of(cut),
                                          lh_draw_fill_get_color(fill));
            }
            lh_draw_backend_end(backend, context);
        }
        return lh_bool_true;
    }

    lh_return_ifn(lh_array_try_reserve(band, count), lh_bool_false);
    lh_math_rect_t whole = first;
    do
    {
        if (lh_math_rect_get_x(lh_addr_of(whole)) == first_left)
        {
            /* A new row: the fills that meet it, in the order of the frame.
               The machine cut every fill to the region, so a fill meets a
               row as wide as the region where their rows of pixels do. */
            const lh_math_scalar_t top = lh_math_rect_get_y(lh_addr_of(whole));
            const lh_math_scalar_t bottom = top + piece_height;
            lh_usize_t *gather = lh_cast_static(lh_usize_t *, lh_array_get_begin(band));
            lh_usize_t gathered = 0U;
            for (lh_usize_t i = 0U; i < count; ++i)
            {
                const lh_math_rect_t *rect = lh_draw_fill_get_rect(lh_addr_of(fills[i]));
                const lh_math_scalar_t y = lh_math_rect_get_y(rect);
                if (lh_interval_ropen_overlaps_range(y, y + lh_math_rect_get_height(rect), top,
                                                     bottom))
                {
                    gather[gathered] = i;
                    ++gathered;
                }
            }
            lh_array_set_size(band, gathered);
        }
        lh_math_rect_t part;
        lh_math_rect_intersection(lh_addr_of(whole), region, lh_addr_of(part));
        lh_draw_backend_begin(backend, context, lh_addr_of(part));
        const lh_math_scalar_t left = lh_math_rect_get_x(lh_addr_of(part));
        const lh_math_scalar_t right = left + lh_math_rect_get_width(lh_addr_of(part));
        const lh_usize_t *indices = lh_cast_static(const lh_usize_t *, lh_array_get_begin(band));
        const lh_usize_t gathered = lh_array_get_size(band);
        for (lh_usize_t i = 0U; i < gathered; ++i)
        {
            const lh_draw_fill_t *fill = lh_addr_of(fills[indices[i]]);
            const lh_math_rect_t *rect = lh_draw_fill_get_rect(fill);
            const lh_math_scalar_t x = lh_math_rect_get_x(rect);
            /* The row already matched the rows of pixels: most fills of a
               row miss a piece across, which two comparisons tell. */
            lh_math_rect_t cut;
            if (lh_interval_ropen_overlaps_range(x, x + lh_math_rect_get_width(rect), left,
                                                 right) &&
                lh_math_rect_try_get_intersection(rect, lh_addr_of(part), lh_addr_of(cut)))
            {
                lh_draw_backend_fill_rect(backend, context, lh_addr_of(cut),
                                          lh_draw_fill_get_color(fill));
            }
        }
        lh_draw_backend_end(backend, context);
    } while (lh_draw_pieces_try_get_next(region, lh_addr_of(first), lh_addr_of(whole)));
    return lh_bool_true;
}

lh_void
lh_draw_pieces_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                    const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                    const lh_math_size_t *cell, const lh_math_size_t *piece)
{
    lh_runtime_check_ifn(lh_draw_pieces_try_play(self, data, size, screen, damage, cell, piece),
                         lh_runtime_error_code_not_accepted);
}

lh_void
lh_draw_pieces_play_fills(const lh_draw_backend_t *backend, lh_ptr context,
                          const lh_draw_fill_t *fills, lh_usize_t count,
                          const lh_math_rect_t *region, const lh_math_size_t *piece,
                          lh_array_t *band)
{
    lh_runtime_check_ifn(
        lh_draw_pieces_try_play_fills(backend, context, fills, count, region, piece, band),
        lh_runtime_error_code_not_accepted);
}
