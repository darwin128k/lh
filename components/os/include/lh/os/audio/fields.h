/**
 * @file fields.h
 * @brief Member fields of ::lh_os_audio_t.
 */

#ifndef LH_OS_AUDIO_FIELDS_H
#define LH_OS_AUDIO_FIELDS_H

/**
 * @def lh_os_audio_fields(handle_type)
 * @brief The output's handle, ::LH_OS_SYSTEM_AUDIO_HANDLE_INVALID while closed, and the
 *        bytes of one frame.
 *
 * @param handle_type ::lh_os_system_audio_handle_t.
 */
#define lh_os_audio_fields(handle_type)                                                            \
    handle_type handle;                                                                            \
    lh_u32_t frame_size

#endif /* LH_OS_AUDIO_FIELDS_H */
