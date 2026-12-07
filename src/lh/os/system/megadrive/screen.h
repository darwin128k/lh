/**
 * @file screen.h
 * @brief The Mega Drive's screen in cells: how many cells it shows, how wide
 *        a plane's map is, and filling a plane's map with one tile.
 *
 * The VDP has no frame buffer: what the screen shows is a plane's map, a grid
 * of cells each naming a tile in VRAM (lh/os/system/megadrive/draw/map.h). The
 * screen is 40 cells across and 28 down; a plane's map is 64 cells across and
 * 32 down (VDP register 16), so the cells past the screen are in the map and
 * are never shown.
 *
 * A plane that is not the picture (plane B behind it) is filled with one blank
 * tile, so the picture's index 0 shows the backdrop colour. Built on vdp.h.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_SCREEN_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_SCREEN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

/** @brief Cells across the screen (H40 mode: 320 pixels). */
#define LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS 40U

/** @brief Cells down the screen (NTSC: 224 lines). */
#define LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS 28U

/** @brief Cells the screen shows: 40 across, 28 down. */
#define LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES                                                        \
    (LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS * LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS)

/** @brief Cells across a plane map (VDP register 16: 64 cells wide). */
#define LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS 64U

/** @brief Cells down a plane map (VDP register 16: 32 cells high). */
#define LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_ROWS 32U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Write the plane map at VRAM @p plane_address so that every cell
 *        names tile @p tile_index (palette line 0, no flip, low priority).
 *
 * Writes through the data port: the VDP's auto-increment must be 2.
 */
lh_void
lh_os_system_megadrive_screen_fill(lh_u16_t plane_address, lh_u16_t tile_index);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_SCREEN_H */
