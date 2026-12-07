/**
 * @file cram.h
 * @brief The Mega Drive's colour memory (CRAM): 64 colours of 9 bits, four
 *        lines of 16, written from LH's colours.
 *
 * LH's `0xRRGGBBAA` colours become CRAM words through color.h. Index 0 of a
 * line is the transparent colour of sprites and planes; where every plane is
 * transparent the backdrop colour shows (register 7).
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_CRAM_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_CRAM_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>
#include <lh/core/ptr.h>

/** @brief Colours in one line of CRAM: what a 4-bit tile pixel can name. */
#define LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS 16U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The byte address of CRAM colour @p index: what a command to the VDP
 *        names it by.
 *
 * CRAM is 64 words, so the colour @p index sits two bytes in for each colour
 * before it. Nothing is checked: an index past the 64 colours of CRAM wraps.
 *
 * @param index The colour, below 64.
 * @return The byte address, `index * 2`.
 */
lh_u16_t
lh_os_system_megadrive_cram_get_address(lh_u16_t index);

/**
 * @brief Write @p count colours into CRAM from colour @p index on.
 *
 * Writes through the data port: the VDP's auto-increment must be 2.
 *
 * @param index  The first CRAM colour, below 64.
 * @param colors `0xRRGGBBAA` colours; not owned.
 * @param count  How many; `index + count` at most 64 (not checked).
 */
lh_void
lh_os_system_megadrive_cram_write_colors(lh_u16_t index, const lh_u32_t *colors, lh_usize_t count);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_CRAM_H */
