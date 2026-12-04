/**
 * @file frame.c
 * @brief Frames counted by the vertical blank interrupt.
 */

#include <lh/os/system/megadrive/frame.h>

volatile lh_u32_t lh_os_system_megadrive_frame_count;

lh_u32_t
lh_os_system_megadrive_frame_get_count(lh_void)
{
    return lh_os_system_megadrive_frame_count;
}

lh_void
lh_os_system_megadrive_frame_enable(lh_void)
{
    /* Supervisor, interrupt mask 5: level 6 (vertical blank) gets through. */
    __asm__ volatile("move.w #0x2500, %%sr" ::: "memory");
}
