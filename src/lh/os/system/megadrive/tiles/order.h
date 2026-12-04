/**
 * @file order.h
 * @brief The order the tiles of an area follow each other in memory:
 *        ::lh_os_system_megadrive_tiles_order_t.
 *
 * The same order is used twice: for a buffer of tiles in RAM
 * (lh/os/system/megadrive/tiles.h) and for the screen's tiles in VRAM
 * (lh/os/system/megadrive/screen.h). When both follow it, a line of tiles
 * goes to VRAM in one DMA, and so does a piece whose lines follow each other
 * on the screen too: a piece as wide as the screen with the order by rows, a
 * piece as tall as the screen with the order by columns. The host picks the
 * order that fits the shape of its pieces and uses it on both sides.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_ORDER_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_ORDER_H

#include <lh/core/byte.h>

/**
 * @def lh_os_system_megadrive_tiles_order_columns
 * @brief Down each column, then the next column to the right: a line is a
 *        column of tiles.
 */
#define lh_os_system_megadrive_tiles_order_columns 0

/**
 * @def lh_os_system_megadrive_tiles_order_rows
 * @brief Across each row, then the next row down: a line is a row of tiles.
 */
#define lh_os_system_megadrive_tiles_order_rows 1

/**
 * @typedef lh_os_system_megadrive_tiles_order_t
 * @brief One of the `lh_os_system_megadrive_tiles_order_*` constants.
 */
typedef lh_byte_t lh_os_system_megadrive_tiles_order_t;

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_ORDER_H */
