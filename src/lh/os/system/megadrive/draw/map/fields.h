/**
 * @file fields.h
 * @brief Members of ::lh_os_system_megadrive_draw_map_t.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_MAP_FIELDS_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_MAP_FIELDS_H

/**
 * @def lh_os_system_megadrive_draw_map_fields
 * @brief The members of the Mega Drive's map backend:
 *
 * - `cells` — the plane's map in RAM, two bytes a cell, the VDP's order; not
 *   owned;
 * - `cell_count` — how many cells the map holds (2048 for a 64 by 32 plane);
 * - `plane_address` — where the plane's map is in VRAM;
 * - `tileset` — the solid tiles the cells name; not owned;
 * - `upload` — how the map goes to VRAM (lh/os/system/megadrive/upload.h);
 * - `damage` — the cells the frame redraws, the whole screen until `begin`
 *   says otherwise (::lh_os_system_megadrive_draw_map_begin).
 *
 * @param byte_type    ::lh_byte_t.
 * @param size_type    ::lh_usize_t.
 * @param address_type ::lh_u16_t.
 * @param tileset_type ::lh_os_system_megadrive_tileset_t.
 * @param upload_type  ::lh_os_system_megadrive_upload_t.
 * @param rect_type    ::lh_math_rect_t.
 */
#define lh_os_system_megadrive_draw_map_fields(byte_type, size_type, address_type, tileset_type,   \
                                               upload_type, rect_type)                             \
    byte_type *cells;                                                                              \
    size_type cell_count;                                                                          \
    address_type plane_address;                                                                    \
    tileset_type const *tileset;                                                                   \
    upload_type upload;                                                                            \
    rect_type damage

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_DRAW_MAP_FIELDS_H */
