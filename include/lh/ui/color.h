/** @file color.h @brief Packed RGBA colour operations for UI palettes. */

#ifndef LH_UI_COLOR_H
#define LH_UI_COLOR_H

#include <lh/core/numeric/fixed/types.h>
#include <lh/core/compiler/extern/c.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Interpolate all four 0xRRGGBBAA channels, rounding to the nearest byte.
 * The amount runs from 0 (first colour) to 255 (last colour).
 */
lh_u32_t
lh_ui_color_mix(lh_u32_t first, lh_u32_t last, lh_u8_t amount);

/**
 * @brief Generate evenly spaced colours into a caller-owned palette.
 *
 * With two or more entries both endpoints are included. One entry receives
 * @p first, and zero entries leaves the buffer untouched. On the NES a painted
 * colour must also be registered with the painter's tile mapping.
 */
void
lh_ui_color_make_ramp(lh_u32_t *palette, lh_u8_t count, lh_u32_t first, lh_u32_t last);

LH_COMPILER_EXTERN_C_END

#endif
