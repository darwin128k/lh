/**
 * @file screen.c
 * @brief The Mega Drive's screen as one tile per cell.
 */

#include <lh/os/system/megadrive/screen.h>

#include <lh/core/numeric/mul.h>
#include <lh/os/system/megadrive/tiles.h>
#include <lh/os/system/megadrive/vdp.h>

lh_u16_t
lh_os_system_megadrive_screen_get_tile_index(lh_os_system_megadrive_tiles_order_t order,
                                             lh_u16_t column, lh_u16_t row)
{
    return lh_cast_static(
        lh_u16_t,
        lh_math_eq(order, lh_os_system_megadrive_tiles_order_columns)
            ? lh_numeric_mul_u16_full(column, LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS) + row
            : lh_numeric_mul_u16_full(row, LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS) + column);
}

lh_void
lh_os_system_megadrive_screen_fill(lh_u16_t plane_address, lh_u16_t tile_index)
{
    lh_os_system_megadrive_vdp_write_command(
        lh_os_system_megadrive_vdp_get_vram_write_command(plane_address));
    for (lh_u16_t cell = 0U; cell < LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS *
                                        LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_ROWS;
         ++cell)
    {
        lh_os_system_megadrive_vdp_write_data(tile_index);
    }
}

lh_u16_t
lh_os_system_megadrive_screen_get_tile_address(lh_os_system_megadrive_tiles_order_t order,
                                               lh_u16_t column, lh_u16_t row)
{
    return lh_cast_static(lh_u16_t,
                          lh_os_system_megadrive_screen_get_tile_index(order, column, row) *
                              LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE);
}

lh_void
lh_os_system_megadrive_screen_map(lh_u16_t plane_address,
                                  lh_os_system_megadrive_tiles_order_t order)
{
    lh_os_system_megadrive_vdp_write_command(
        lh_os_system_megadrive_vdp_get_vram_write_command(plane_address));
    for (lh_u16_t row = 0U; row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_ROWS; ++row)
    {
        for (lh_u16_t column = 0U; column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS; ++column)
        {
            const lh_bool_t visible = column < LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS &&
                                      row < LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS;
            lh_os_system_megadrive_vdp_write_data(
                visible ? lh_os_system_megadrive_screen_get_tile_index(order, column, row) : 0U);
        }
    }
}
