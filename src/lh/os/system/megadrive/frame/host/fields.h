/**
 * @file fields.h
 * @brief Members of ::lh_os_system_megadrive_frame_host_t.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_FRAME_HOST_FIELDS_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_FRAME_HOST_FIELDS_H

/**
 * @def lh_os_system_megadrive_frame_host_fields
 * @brief The members of the Mega Drive's frame host: the whole chain a frame
 *        goes through, owned by value.
 *
 * - `map` — the map backend: the plane's map in RAM, the tiles its cells name
 *   and how the map goes to VRAM (lh/os/system/megadrive/draw/map.h);
 * - `map_table` — the map backend's slots, the table the converter passes its
 *   primitives on to (lh/core/draw/backend.h);
 * - `palette` — the colours a pixel names by index; the context of the
 *   converter's `convert` call (lh/core/draw/palette.h);
 * - `converter` — the link between the machine and the map backend
 *   (lh/core/draw/converter.h);
 * - `converter_table` — the converter's slots, the table the machine plays
 *   into (lh/core/draw/converter/backend.h);
 * - `machine` — the player of display lists (lh/core/draw/machine.h).
 *
 * The chain is wired by address inside the host, so the host must stay where
 * it was set up: `machine` points at `converter_table`, `converter` at
 * `map_table` and `palette`, and the context of `map_table` is `map`. A host
 * that is copied leaves those pointers naming the original.
 *
 * @param map_type       ::lh_os_system_megadrive_draw_map_t.
 * @param backend_type   ::lh_draw_backend_t.
 * @param palette_type   ::lh_draw_palette_t.
 * @param converter_type ::lh_draw_converter_t.
 * @param machine_type   ::lh_draw_machine_t.
 */
#define lh_os_system_megadrive_frame_host_fields(map_type, backend_type, palette_type,             \
                                                 converter_type, machine_type)                     \
    map_type map;                                                                                  \
    backend_type map_table;                                                                        \
    palette_type palette;                                                                          \
    converter_type converter;                                                                      \
    backend_type converter_table;                                                                  \
    machine_type machine

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_FRAME_HOST_FIELDS_H */
