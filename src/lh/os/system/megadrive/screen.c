/**
 * @file screen.c
 * @brief The Mega Drive's screen in cells: filling a plane's map.
 */

#include <lh/os/system/megadrive/screen.h>

#include <lh/os/system/megadrive/vdp.h>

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
