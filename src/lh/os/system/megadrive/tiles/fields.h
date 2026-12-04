/**
 * @file fields.h
 * @brief Members of ::lh_os_system_megadrive_tiles_t.
 *
 * The buffer owns nothing: the bytes are the caller's, and the area only says
 * which pixels of the list they hold.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_FIELDS_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_FIELDS_H

/**
 * @def lh_os_system_megadrive_tiles_fields
 * @brief The members of a buffer of 4-bit tiles:
 *
 * - `data` — the first byte of the first tile, not owned;
 * - `area` — the pixels the buffer holds, in list coordinates, on the tile
 *   grid (origin and size multiples of ::LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE).
 *
 * @param byte_type ::lh_byte_t.
 * @param rect_type ::lh_math_rect_t.
 */
#define lh_os_system_megadrive_tiles_fields(byte_type, rect_type)                                  \
    byte_type *data;                                                                               \
    rect_type area

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_TILES_FIELDS_H */
