/**
 * @file frame.h
 * @brief Frames counted by the vertical blank interrupt.
 *
 * The startup (cmake/platform/megadrive/crt0.s) routes the VDP's vertical
 * blank interrupt (level 6) to a handler that adds one to
 * ::lh_os_system_megadrive_frame_count, so a program reads how many frames
 * have passed: once per 1/60 s on NTSC. The interrupt is off until the
 * program turns it on: VDP register 1 bit 5, then
 * ::lh_os_system_megadrive_frame_enable.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_FRAME_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_FRAME_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Frames since the counting began; the vertical blank interrupt adds
 *        one. Written by the startup's handler only.
 */
extern volatile lh_u32_t lh_os_system_megadrive_frame_count;

/** @brief Frames counted so far. */
lh_u32_t lh_os_system_megadrive_frame_get_count(lh_void);

/**
 * @brief Let the 68000 take the vertical blank interrupt: its mask goes from
 *        7 down to 5. The VDP still sends it only with register 1 bit 5 on.
 */
lh_void lh_os_system_megadrive_frame_enable(lh_void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_FRAME_H */
