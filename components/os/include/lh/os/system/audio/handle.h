/**
 * @file handle.h
 * @brief Raw audio output handle and its "no output" sentinel.
 *
 * What the backend keeps for an open output, by pointer: on every platform that is more
 * than the handle the system gives.
 */

#ifndef LH_OS_SYSTEM_AUDIO_HANDLE_H
#define LH_OS_SYSTEM_AUDIO_HANDLE_H

#include <lh/core/null.h>

/**
 * @typedef lh_os_system_audio_handle_t
 * @brief Raw audio output handle.
 */
typedef lh_ptr lh_os_system_audio_handle_t;

/**
 * @def LH_OS_SYSTEM_AUDIO_HANDLE_INVALID
 * @brief Sentinel for "no output".
 */
#define LH_OS_SYSTEM_AUDIO_HANDLE_INVALID lh_null

#endif /* LH_OS_SYSTEM_AUDIO_HANDLE_H */
