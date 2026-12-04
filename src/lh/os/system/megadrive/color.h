/**
 * @file color.h
 * @brief LH's colours as the Mega Drive's: a CRAM word of 9 bits.
 *
 * A CRAM word is `0000 BBB0 GGG0 RRR0`: three bits of each channel. LH's
 * colours are `0xRRGGBBAA` (lh/core/draw/color.h); the top three bits of
 * each channel are kept and alpha is dropped. Plain arithmetic, no hardware:
 * cram.h writes the words into the VDP.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_COLOR_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_COLOR_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The CRAM word nearest to @p color: the top three bits of red, green
 *        and blue; alpha dropped.
 *
 * @param color `0xRRGGBBAA`.
 * @return `0000 BBB0 GGG0 RRR0`.
 */
lh_u16_t
lh_os_system_megadrive_color_to_cram(lh_u32_t color);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_COLOR_H */
