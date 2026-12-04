/**
 * @file screen.h
 * @brief The Mega Drive's screen as a picture made of tiles: every cell of
 *        the 320 by 224 screen shows a tile of its own.
 *
 * The VDP has no frame buffer: a plane is a map of cells, each naming a tile
 * in VRAM. Mapped once so that cell (column, row) names tile
 * `column * 28 + row`, the 1120 tiles from VRAM address 0 become a picture
 * that is drawn pixel by pixel: writing a tile's 32 bytes changes those
 * 8 by 8 pixels of the screen. They take 35 KB of the 64 KB of VRAM.
 *
 * The tiles are numbered down each column, as lh/os/system/megadrive/tiles.h
 * stores them: a column of the screen is one run of VRAM, and a piece as
 * tall as the screen goes up in one DMA.
 *
 * The plane map is plane A's, 64 cells across (VDP register 16); the cells
 * past the screen name tile 0 and are never shown. A plane that is not the
 * picture (plane B behind it) is filled with one blank tile, so the picture's
 * index 0 shows the backdrop colour. Built on vdp.h.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_SCREEN_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_SCREEN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>
#include <lh/os/system/megadrive/tiles/order.h>

/** @brief Cells across the screen (H40 mode: 320 pixels). */
#define LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS 40U

/** @brief Cells down the screen (NTSC: 224 lines). */
#define LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS 28U

/** @brief Tiles the screen takes: one per cell, from VRAM address 0. */
#define LH_OS_SYSTEM_MEGADRIVE_SCREEN_TILES                                                        \
    (LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS * LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS)

/** @brief Cells across a plane map (VDP register 16: 64 cells wide). */
#define LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS 64U

/** @brief Cells down a plane map (VDP register 16: 32 cells high). */
#define LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_ROWS 32U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The tile cell (@p column, @p row) of the screen shows, its tiles
 *        numbered in @p order.
 *
 * @param order  The order of the screen's tiles.
 * @param column Below ::LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS (not checked).
 * @param row    Below ::LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS (not checked).
 * @return `column * 28 + row` by columns, `row * 40 + column` by rows.
 */
lh_u16_t
lh_os_system_megadrive_screen_get_tile_index(lh_os_system_megadrive_tiles_order_t order,
                                             lh_u16_t column, lh_u16_t row);

/**
 * @brief Write the plane map at VRAM @p plane_address so that every cell
 *        names tile @p tile_index (palette line 0, no flip, low priority).
 *
 * Writes through the data port: the VDP's auto-increment must be 2.
 */
lh_void
lh_os_system_megadrive_screen_fill(lh_u16_t plane_address, lh_u16_t tile_index);

/**
 * @brief The VRAM address of the tile cell (@p column, @p row) shows, its
 *        tiles numbered in @p order: where its 32 bytes go.
 */
lh_u16_t
lh_os_system_megadrive_screen_get_tile_address(lh_os_system_megadrive_tiles_order_t order,
                                               lh_u16_t column, lh_u16_t row);

/**
 * @brief Write the plane map at VRAM @p plane_address so that every screen
 *        cell names its own tile, numbered in @p order, and every cell past
 *        the screen tile 0.
 *
 * Writes through the data port: the VDP's auto-increment must be 2.
 *
 * @param plane_address Where the plane's map is (register 2 for plane A).
 * @param order         The order the host's buffers of tiles use too.
 */
lh_void
lh_os_system_megadrive_screen_map(lh_u16_t plane_address,
                                  lh_os_system_megadrive_tiles_order_t order);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_SCREEN_H */
