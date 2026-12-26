/**
 * @file alsa.h
 * @brief Backend-private: the part of libasound the Linux audio output uses, declared by us
 *        instead of `<alsa/asoundlib.h>`.
 *
 * Same rules as x11.h: libasound is **not linked** but opened the first time an output is,
 * so that a program on a machine without sound starts all the same. PulseAudio and PipeWire
 * are behind it: both install themselves as its default device.
 */

#ifndef LH_SRC_OS_SYSTEM_POSIX_ALSA_H
#define LH_SRC_OS_SYSTEM_POSIX_ALSA_H

#include <lh/core/bit/endian.h>
#include <lh/os/system/posix/alsa/fields.h>

/** @brief `snd_pcm_t`: only ever a pointer. */
typedef struct lh_os_system_posix_snd_pcm lh_os_system_posix_snd_pcm_t;

/** `SND_PCM_STREAM_PLAYBACK`. */
#define LH_OS_SYSTEM_POSIX_SND_PCM_STREAM_PLAYBACK 0
/** `SND_PCM_NONBLOCK`. */
#define LH_OS_SYSTEM_POSIX_SND_PCM_NONBLOCK 1
/** `SND_PCM_FORMAT_S16`: `S16_LE` or `S16_BE`, whichever the machine is. */
#if LH_BIT_BIG_ENDIAN
#    define LH_OS_SYSTEM_POSIX_SND_PCM_FORMAT_S16 3
#else
#    define LH_OS_SYSTEM_POSIX_SND_PCM_FORMAT_S16 2
#endif
/** `SND_PCM_ACCESS_RW_INTERLEAVED`: the channels of a frame side by side. */
#define LH_OS_SYSTEM_POSIX_SND_PCM_ACCESS_RW_INTERLEAVED 3
/** `SND_PCM_STATE_PREPARED`: has samples or can take them, and is not playing. */
#define LH_OS_SYSTEM_POSIX_SND_PCM_STATE_PREPARED 2

/**
 * @brief libasound, opened at run time: one function pointer per call the backend makes,
 *        named as ALSA names them.
 */
struct lh_os_system_posix_alsa
{
    /** Members: ::lh_os_system_posix_alsa_fields. */
    lh_os_system_posix_alsa_fields;
};
/** @copybrief lh_os_system_posix_alsa */
typedef struct lh_os_system_posix_alsa lh_os_system_posix_alsa_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief libasound, loaded on the first call and kept for the life of the process.
 *
 * @return The functions, or `lh_null` when there is no libasound on this machine or it
 *         lacks one of them.
 */
const lh_os_system_posix_alsa_t *
lh_os_system_posix_alsa_load(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_POSIX_ALSA_H */
