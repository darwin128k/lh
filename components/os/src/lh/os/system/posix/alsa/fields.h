/**
 * @file fields.h
 * @brief Member fields of ::lh_os_system_posix_alsa_t.
 */

#ifndef LH_SRC_OS_SYSTEM_POSIX_ALSA_FIELDS_H
#define LH_SRC_OS_SYSTEM_POSIX_ALSA_FIELDS_H

/**
 * @def lh_os_system_posix_alsa_fields
 * @brief One pointer per libasound call, with ALSA's name and ALSA's signature.
 *
 * `snd_pcm_uframes_t` is `unsigned long` and `snd_pcm_sframes_t` is `long`.
 */
#define lh_os_system_posix_alsa_fields                                                             \
    int (*snd_pcm_open)(lh_os_system_posix_snd_pcm_t * *pcm, const char *name, int stream,         \
                        int mode);                                                                 \
    int (*snd_pcm_close)(lh_os_system_posix_snd_pcm_t * pcm);                                      \
    int (*snd_pcm_set_params)(lh_os_system_posix_snd_pcm_t * pcm, int format, int access,          \
                              unsigned int channels, unsigned int rate, int soft_resample,         \
                              unsigned int latency);                                               \
    int (*snd_pcm_get_params)(lh_os_system_posix_snd_pcm_t * pcm, unsigned long *buffer_size,      \
                              unsigned long *period_size);                                         \
    long (*snd_pcm_writei)(lh_os_system_posix_snd_pcm_t * pcm, const void *buffer,                 \
                           unsigned long size);                                                    \
    long (*snd_pcm_avail_update)(lh_os_system_posix_snd_pcm_t * pcm);                              \
    int (*snd_pcm_state)(lh_os_system_posix_snd_pcm_t * pcm);                                      \
    int (*snd_pcm_start)(lh_os_system_posix_snd_pcm_t * pcm);                                      \
    int (*snd_pcm_drop)(lh_os_system_posix_snd_pcm_t * pcm);                                       \
    int (*snd_pcm_recover)(lh_os_system_posix_snd_pcm_t * pcm, int error, int silent)

#endif /* LH_SRC_OS_SYSTEM_POSIX_ALSA_FIELDS_H */
