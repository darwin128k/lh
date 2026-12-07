/**
 * @file cram.c
 * @brief LH's colours into the Mega Drive's CRAM.
 */

#include <lh/os/system/megadrive/cram.h>

#include <lh/os/system/megadrive/color.h>
#include <lh/os/system/megadrive/vdp.h>

lh_u16_t
lh_os_system_megadrive_cram_get_address(lh_u16_t index)
{
    return lh_cast_static(lh_u16_t, index * 2U);
}

lh_void
lh_os_system_megadrive_cram_write_colors(lh_u16_t index, const lh_u32_t *colors, lh_usize_t count)
{
    lh_os_system_megadrive_vdp_write_command(lh_os_system_megadrive_vdp_get_cram_write_command(
        lh_os_system_megadrive_cram_get_address(index)));
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_os_system_megadrive_vdp_write_data(lh_os_system_megadrive_color_to_cram(colors[i]));
    }
}
