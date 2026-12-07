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

/**
 * @def LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE
 * @brief Lines a vertical blank has to run before the frame counter has
 *        caught up with the beam.
 *
 * The level-6 interrupt is raised by the start of a blank and takes cycles to
 * run, so a count read in the first cycles of a blank is one frame behind the
 * beam and every figure taken from it is a frame too long. Two lines into the
 * blank it has run. A host that reads the counter inside a blank waits for
 * this phase first
 * (::lh_os_system_megadrive_vdp_wait_vblank_phase); the price is two lines of
 * the blank's 38.
 */
#define LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE 2U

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
