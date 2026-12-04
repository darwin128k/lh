/**
 * @file fields.h
 * @brief Members of ::lh_os_system_megadrive_upload_t.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_UPLOAD_FIELDS_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_UPLOAD_FIELDS_H

/**
 * @def lh_os_system_megadrive_upload_fields
 * @brief The members of an upload to the Mega Drive's video RAM:
 *
 * - `budget` — bytes of DMA one vertical blank takes (measured: 7168 in H40,
 *   NTSC);
 * - `used` — bytes sent in the current blank so far.
 *
 * @param size_type ::lh_usize_t.
 */
#define lh_os_system_megadrive_upload_fields(size_type)                                            \
    size_type budget;                                                                              \
    size_type used

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_UPLOAD_FIELDS_H */
