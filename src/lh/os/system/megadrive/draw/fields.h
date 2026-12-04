/**
 * @file fields.h
 * @brief Members of ::lh_os_system_megadrive_draw_t.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_FIELDS_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_FIELDS_H

/**
 * @def lh_os_system_megadrive_draw_fields
 * @brief The members of the Mega Drive's drawing backend:
 *
 * - `buffer` — the piece's tiles in RAM, word-aligned (DMA reads words); not
 *   owned;
 * - `capacity` — bytes of `buffer`: the largest piece it holds;
 * - `budget` — bytes of DMA one vertical blank takes (measured: 7168 in H40,
 *   NTSC);
 * - `used` — bytes sent in the current blank so far;
 * - `tiles` — the piece being drawn: `buffer` over the piece's area.
 *
 * @param byte_type  ::lh_byte_t.
 * @param size_type  ::lh_usize_t.
 * @param tiles_type ::lh_os_system_megadrive_tiles_t.
 */
#define lh_os_system_megadrive_draw_fields(byte_type, size_type, tiles_type)                       \
    byte_type *buffer;                                                                             \
    size_type capacity;                                                                            \
    size_type budget;                                                                              \
    size_type used;                                                                                \
    tiles_type tiles

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_FIELDS_H */
