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
 * - `buffer` — RAM for the tiles of the pieces waiting for DMA, word-aligned;
 *   not owned;
 * - `capacity` — bytes of `buffer`; at least the largest piece;
 * - `budget` — bytes of DMA one vertical blank takes (measured: 7168 in H40,
 *   NTSC);
 * - `used` — bytes sent in the current blank so far;
 * - `clears` — whether a piece is cleared to index 0 before it is drawn;
 * - `areas` — the areas of the pieces waiting for DMA, in drawing order; not
 *   owned;
 * - `area_capacity` — how many `areas` holds;
 * - `queued` — pieces waiting;
 * - `filled` — bytes of `buffer` their tiles take;
 * - `tiles` — the piece being drawn, in `buffer` after the waiting ones.
 *
 * @param byte_type  ::lh_byte_t.
 * @param size_type  ::lh_usize_t.
 * @param bool_type  ::lh_bool_t.
 * @param rect_type  ::lh_math_rect_t.
 * @param order_type ::lh_os_system_megadrive_tiles_order_t.
 * @param tiles_type ::lh_os_system_megadrive_tiles_t.
 */
#define lh_os_system_megadrive_draw_fields(byte_type, size_type, bool_type, rect_type, order_type, \
                                           tiles_type)                                             \
    byte_type *buffer;                                                                             \
    size_type capacity;                                                                            \
    size_type budget;                                                                              \
    size_type used;                                                                                \
    bool_type clears;                                                                              \
    rect_type *areas;                                                                              \
    size_type area_capacity;                                                                       \
    size_type queued;                                                                              \
    size_type filled;                                                                              \
    order_type order;                                                                              \
    tiles_type tiles

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_FIELDS_H */
