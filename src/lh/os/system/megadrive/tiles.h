/**
 * @file tiles.h
 * @brief The Mega Drive's 4-bit tile: its size and the byte a solid tile is
 *        made of.
 *
 * The VDP stores a tile as 8 rows of 4 bytes, each byte two pixels of 4 bits,
 * the left pixel in the high nibble. A solid tile — every pixel the same
 * palette index — is one byte repeated over
 * ::LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE bytes: what a tileset builds
 * (lh/os/system/megadrive/tileset.h) and what a plane's map names
 * (lh/os/system/megadrive/draw/map.h).
 *
 * A pixel is an index into a line of CRAM, not a colour: colours are turned
 * into indices before they get here (a converter with a palette,
 * lh/core/draw/converter.h).
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_H

#include <lh/core/byte.h>
#include <lh/core/compiler/extern/c.h>

/**
 * @def LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE
 * @brief Pixels on each side of one tile.
 */
#define LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE 8

/**
 * @def LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE
 * @brief Bytes of one tile: 8 rows of 8 pixels, 4 bits each.
 */
#define LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE 32U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief A byte of two pixels of the same index: @p index in both nibbles.
 *
 * @param index A palette index, below 16.
 * @return The byte `index * 0x11`.
 */
lh_byte_t
lh_os_system_megadrive_tiles_get_pair(lh_u8_t index);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_H */
