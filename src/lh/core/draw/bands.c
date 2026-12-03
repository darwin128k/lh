/**
 * @file bands.c
 * @brief Play a display list over a damaged region one band at a time.
 */

#include <lh/core/draw/bands.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_draw_bands_try_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                       const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                       const lh_math_size_t *cell)
{
    lh_math_rect_t cut;
    lh_return_ifn(lh_math_rect_try_get_intersection(damage, screen, lh_addr_of(cut)), lh_bool_true);
    lh_math_rect_t grid;
    lh_draw_rect_round_out(lh_addr_of(cut), cell, lh_addr_of(grid));

    const lh_math_scalar_t height = lh_math_size_get_height(cell);
    const lh_math_scalar_t bottom =
        lh_math_rect_get_y(lh_addr_of(grid)) + lh_math_rect_get_height(lh_addr_of(grid));
    for (lh_math_scalar_t top = lh_math_rect_get_y(lh_addr_of(grid)); top < bottom; top += height)
    {
        lh_math_rect_t band;
        lh_math_rect_init(lh_addr_of(band), lh_math_rect_get_x(lh_addr_of(grid)), top,
                          lh_math_rect_get_width(lh_addr_of(grid)), height);
        lh_return_ifn(lh_draw_machine_try_play(self, data, size, lh_addr_of(band)), lh_bool_false);
    }
    return lh_bool_true;
}

lh_void
lh_draw_bands_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                   const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                   const lh_math_size_t *cell)
{
    lh_runtime_check_ifn(lh_draw_bands_try_play(self, data, size, screen, damage, cell),
                         lh_runtime_error_code_not_accepted);
}
