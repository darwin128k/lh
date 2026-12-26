/**
 * @file audio.h
 * @brief Kernel audio output primitives on a raw ::lh_os_system_audio_handle_t.
 *
 * The only place that talks to `waveOut` (Windows), ALSA (Linux) or AudioQueue (Apple).
 * One contract on every platform; the backend is picked by CMake.
 *
 * The output is the system's default one, and the samples are signed 16-bit in the byte
 * order of the machine, the channels of a frame side by side. ALSA is opened at run time,
 * as libX11 is: a program that never plays anything does not need it.
 *
 * Requires ::LH_LIBRARY_OPTION_OS.
 */

#ifndef LH_OS_SYSTEM_AUDIO_H
#define LH_OS_SYSTEM_AUDIO_H

#include <lh/config/require.h>
#include <lh/os/result.h>
#include <lh/os/system/audio/handle.h>

lh_config_require(LH_LIBRARY_OPTION_OS, "lh/os/system/audio.h");

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Open the default output for @p rate frames per second of @p channels channels.
 *
 * @return Open handle, or ::LH_OS_SYSTEM_AUDIO_HANDLE_INVALID when there is no output or
 *         it does not take that format.
 */
lh_os_system_audio_handle_t
lh_os_system_audio_open(lh_u32_t rate, lh_u8_t channels);

/**
 * @brief Close @p handle; what has not been played is dropped. No-op when invalid.
 */
lh_void
lh_os_system_audio_close(lh_os_system_audio_handle_t handle);

/**
 * @brief Hand @p size bytes of samples over to be played after those before them, without
 *        waiting.
 *
 * @return Bytes taken, ::LH_OS_RESULT_PENDING when there is no room for any now, or
 *         ::LH_OS_RESULT_INVALID on failure (the output is gone).
 */
lh_ssize_t
lh_os_system_audio_write(lh_os_system_audio_handle_t handle, const lh_ptr buf, lh_usize_t size);

/**
 * @brief How many bytes given to @p handle have not been played yet.
 */
lh_usize_t
lh_os_system_audio_get_queued(lh_os_system_audio_handle_t handle);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_SYSTEM_AUDIO_H */
