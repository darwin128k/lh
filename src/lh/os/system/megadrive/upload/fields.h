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
 * - `used` — bytes sent in the blank `blank` names, so far;
 * - `blank` — which blank `used` belongs to: the frame counter read once that
 *   blank had run ::LH_OS_SYSTEM_MEGADRIVE_FRAME_SETTLED_PHASE lines, or
 *   ::LH_OS_SYSTEM_MEGADRIVE_UPLOAD_BLANK_NONE before the first one.
 *
 * @param size_type  ::lh_usize_t.
 * @param frame_type ::lh_u32_t.
 */
#define lh_os_system_megadrive_upload_fields(size_type, frame_type)                                \
    size_type budget;                                                                              \
    size_type used;                                                                                \
    frame_type blank

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_UPLOAD_FIELDS_H */
