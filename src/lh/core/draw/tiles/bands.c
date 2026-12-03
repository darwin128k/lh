/**
 * @file bands.c
 * @brief Draw a damaged region into tiles one band at a time.
 */

#include <lh/core/draw/tiles/bands.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

lh_usize_t
lh_draw_tiles_bands_get_size_of_bytes(lh_math_scalar_t screen_width)
{
    const lh_usize_t columns = lh_cast_static(
        lh_usize_t, (screen_width + LH_DRAW_TILES_TILE_SIZE - 1) / LH_DRAW_TILES_TILE_SIZE);
    return columns * LH_DRAW_TILES_TILE_PACKED_SIZE;
}

lh_bool_t
lh_draw_tiles_bands_try_play(lh_draw_tiles_t *tiles, lh_draw_machine_t *machine,
                             const lh_byte_t *data, lh_usize_t size, const lh_math_rect_t *screen,
                             const lh_math_rect_t *damage, lh_draw_tiles_bands_fn *ready,
                             lh_ptr context)
{
    lh_assert_runtime_ref(ready);
    lh_math_rect_t cut;
    lh_return_ifn(lh_math_rect_try_get_intersection(damage, screen, lh_addr_of(cut)), lh_bool_true);
    lh_math_rect_t grid;
    lh_draw_tiles_round_out(lh_addr_of(cut), lh_addr_of(grid));

    const lh_math_scalar_t bottom =
        lh_math_rect_get_y(lh_addr_of(grid)) + lh_math_rect_get_height(lh_addr_of(grid));
    for (lh_math_scalar_t top = lh_math_rect_get_y(lh_addr_of(grid)); top < bottom;
         top += LH_DRAW_TILES_TILE_SIZE)
    {
        lh_math_rect_t *band = lh_draw_tiles_get_area_mut(tiles);
        lh_math_rect_init(band, lh_math_rect_get_x(lh_addr_of(grid)), top,
                          lh_math_rect_get_width(lh_addr_of(grid)), LH_DRAW_TILES_TILE_SIZE);
        lh_draw_tiles_clear(tiles, 0U);
        lh_return_ifn(lh_draw_machine_try_play(machine, data, size, band), lh_bool_false);
        ready(context, tiles);
    }
    return lh_bool_true;
}
