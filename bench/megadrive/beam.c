/**
 * @file beam.c
 * @brief The beam helpers the Mega Drive bench stands share, written against
 *        the VDP's HV counter.
 */

#include "beam.h"

#include <lh/os/system/megadrive/vdp.h>

lh_void
lh_megadrive_bench_beam_wait_vblank_end(lh_void)
{
    lh_os_system_megadrive_vdp_wait_vblank_start();
    while (
        lh_os_system_megadrive_vdp_is_beam_in_vblank(lh_os_system_megadrive_vdp_get_hv_counter()))
    {
    }
}

lh_void
lh_megadrive_bench_beam_wait_beam_line(lh_u32_t line)
{
    lh_megadrive_bench_beam_wait_vblank_end();
    while (lh_os_system_megadrive_vdp_get_beam_line(lh_os_system_megadrive_vdp_get_hv_counter()) <
           line)
    {
    }
}

lh_u32_t
lh_megadrive_bench_beam_play_start_line(lh_u32_t play_lines, lh_u32_t phase)
{
    const lh_u32_t latest = LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_START_LINE + phase;
    if (play_lines >= latest)
    {
        return 0U;
    }
    return latest - play_lines;
}

lh_u32_t
lh_megadrive_bench_beam_elapsed_scanlines(lh_u32_t f0, lh_u16_t hv0, lh_u32_t f1, lh_u16_t hv1)
{
    const lh_u32_t t0 = f0 * LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME +
                        lh_os_system_megadrive_vdp_get_vblank_phase(hv0);
    const lh_u32_t t1 = f1 * LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME +
                        lh_os_system_megadrive_vdp_get_vblank_phase(hv1);
    return t1 - t0;
}
