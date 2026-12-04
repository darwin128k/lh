/**
 * @file fields.h
 * @brief Members of ::lh_os_system_megadrive_tileset_t.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_TILESET_FIELDS_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_TILESET_FIELDS_H

/**
 * @def lh_os_system_megadrive_tileset_fields
 * @brief The members of the Mega Drive's tileset:
 *
 * - `buffer` — RAM for the tiles themselves, word-aligned; not owned;
 * - `capacity` — bytes of `buffer`, at least the tiles of a line of CRAM;
 * - `address` — the VRAM address of the first of them;
 * - `upload` — how they go to VRAM (lh/os/system/megadrive/upload.h).
 *
 * @param byte_type    ::lh_byte_t.
 * @param size_type    ::lh_usize_t.
 * @param address_type ::lh_u16_t.
 * @param upload_type  ::lh_os_system_megadrive_upload_t.
 */
#define lh_os_system_megadrive_tileset_fields(byte_type, size_type, address_type, upload_type)     \
    byte_type *buffer;                                                                             \
    size_type capacity;                                                                            \
    address_type address;                                                                          \
    upload_type upload

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_TILESET_FIELDS_H */
