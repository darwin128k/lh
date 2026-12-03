/**
 * @file pieces.c
 * @brief Play a display list over a damaged region one piece at a time.
 */

#include <lh/core/draw/pieces.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_draw_pieces_try_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                        const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                        const lh_math_size_t *cell, const lh_math_size_t *piece)
{
    lh_math_rect_t cut;
    lh_return_ifn(lh_math_rect_try_get_intersection(damage, screen, lh_addr_of(cut)), lh_bool_true);
    lh_math_rect_t region;
    lh_draw_rect_round_out(lh_addr_of(cut), cell, lh_addr_of(region));
    /* The whole pieces that cover the region; each is cut back to it. */
    lh_math_rect_t outer;
    lh_draw_rect_round_out(lh_addr_of(region), piece, lh_addr_of(outer));

    const lh_math_scalar_t width = lh_math_size_get_width(piece);
    const lh_math_scalar_t height = lh_math_size_get_height(piece);
    const lh_math_scalar_t left = lh_math_rect_get_x(lh_addr_of(outer));
    const lh_math_scalar_t right = left + lh_math_rect_get_width(lh_addr_of(outer));
    const lh_math_scalar_t bottom =
        lh_math_rect_get_y(lh_addr_of(outer)) + lh_math_rect_get_height(lh_addr_of(outer));
    for (lh_math_scalar_t top = lh_math_rect_get_y(lh_addr_of(outer)); top < bottom; top += height)
    {
        for (lh_math_scalar_t x = left; x < right; x += width)
        {
            lh_math_rect_t whole;
            lh_math_rect_init(lh_addr_of(whole), x, top, width, height);
            lh_math_rect_t part;
            lh_math_rect_intersection(lh_addr_of(whole), lh_addr_of(region), lh_addr_of(part));
            lh_return_ifn(lh_draw_machine_try_play(self, data, size, lh_addr_of(part)),
                          lh_bool_false);
        }
    }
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
