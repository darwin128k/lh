/**
 * @file audio.h
 * @brief The default audio output, as an ::lh_io_writer_t of 16-bit samples.
 *
 * Opened for a rate and a number of channels, and written without waiting: a write queues
 * the samples behind those already there and returns. Sound is a stream with a clock of
 * its own, so the one thing a player has to know is how much is left to play
 * (::lh_os_audio_get_queued): with nothing left there is a gap, and with too much the
 * sound is late.
 *
 * Samples are signed 16-bit in the byte order of the machine, the channels of a frame side
 * by side, and are written in whole frames. An output is used from one thread at a time.
 *
 * Requires ::LH_LIBRARY_OPTION_OS.
 */

#ifndef LH_OS_AUDIO_H
#define LH_OS_AUDIO_H

#include <lh/config/require.h>
#include <lh/core/io/writer.h>
#include <lh/os/audio/fields.h>
#include <lh/os/system/audio/handle.h>

lh_config_require(LH_LIBRARY_OPTION_OS, "lh/os/audio.h");

/**
 * @struct lh_os_audio
 * @brief One audio output.
 */
struct lh_os_audio
{
    /** Members: ::lh_os_audio_fields. */
    lh_os_audio_fields(lh_os_system_audio_handle_t);
};
/** @copybrief lh_os_audio */
typedef struct lh_os_audio lh_os_audio_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Start closed.
 */
lh_void
lh_os_audio_init(lh_os_audio_t *self);

/**
 * @brief Open the default output. Closes whatever @p self had open first.
 *
 * @param self     Output to open.
 * @param rate     Frames per second, `48000` for one.
 * @param channels Samples of a frame: 1 or 2.
 *
 * @return ::lh_bool_true when open; ::lh_bool_false on a machine with nothing to play on,
 *         and for a format it does not take.
 */
lh_bool_t
lh_os_audio_open(lh_os_audio_t *self, lh_u32_t rate, lh_u8_t channels);

/**
 * @brief Close the output; what has not been played is dropped. Safe on one that is not
 *        open.
 */
lh_void
lh_os_audio_close(lh_os_audio_t *self);

/**
 * @brief Whether @p self has an output open.
 */
lh_bool_t
lh_os_audio_is_open(const lh_os_audio_t *self);

/**
 * @brief ::lh_io_writer_write_fn over @p self (an ::lh_os_audio_t *): queue samples to be
 *        played after those before them.
 *
 * What is past the last whole frame of @p buf is not taken.
 *
 * @return Bytes queued, ::LH_IO_PENDING when there is no room for any now, or a negative
 *         value on failure, a closed output among them.
 */
lh_ssize_t
lh_os_audio_write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size);

/**
 * @brief How many of the bytes written have not been played yet.
 *
 * Counted as the system counts: on Windows and Apple a write leaves the count as a whole,
 * when its last sample has been played; on Linux samples leave it when the device takes
 * them, and a sound server between the two may take some ahead.
 *
 * @return The bytes; `0` for a closed output.
 */
lh_usize_t
lh_os_audio_get_queued(const lh_os_audio_t *self);

/**
 * @brief The output as a writer.
 *
 * @param self Output; must outlive the writer.
 * @param out  Receives the writer; must not be null.
 */
lh_void
lh_os_audio_get_writer(lh_os_audio_t *self, lh_io_writer_t *out);

/**
 * @brief The native output handle (level 1).
 *
 * ::LH_OS_SYSTEM_AUDIO_HANDLE_INVALID while the output is closed.
 *
 * @param self The output; checked by ::lh_assert_runtime_ref.
 */
lh_os_system_audio_handle_t
lh_os_audio_get_handle(const lh_os_audio_t *self);

/**
 * @brief Store the native output handle (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self   The output; checked by ::lh_assert_runtime_ref.
 * @param handle The new value.
 */
lh_void
lh_os_audio_set_handle(lh_os_audio_t *self, lh_os_system_audio_handle_t handle);

/**
 * @brief The bytes of one frame, `0` before the first open (level 1).
 *
 * @param self The output; checked by ::lh_assert_runtime_ref.
 */
lh_u32_t
lh_os_audio_get_frame_size(const lh_os_audio_t *self);

/**
 * @brief Store the bytes of one frame (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self       The output; checked by ::lh_assert_runtime_ref.
 * @param frame_size The new value.
 */
lh_void
lh_os_audio_set_frame_size(lh_os_audio_t *self, lh_u32_t frame_size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_AUDIO_H */
