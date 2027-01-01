/**
 * @file terminal.h
 * @brief Standard input, output or error output as an ::lh_io_stream_t.
 *
 * What a console program talks through. Text is UTF-8 on every platform: a Windows console
 * is written and read in UTF-16 underneath, and neither its code page nor its mode is
 * changed. The bytes may be cut anywhere, also inside a character. Line ends stay as they
 * are; a Windows console ends a typed line with CR LF.
 *
 * The same stream may be a file or a pipe instead, and then bytes pass unchanged.
 * ::lh_os_terminal_is_interactive tells the two apart, for a program that draws colours or
 * asks questions only when somebody is there.
 *
 * The stream belongs to the process, so there is nothing to close. Nothing is buffered: a
 * write is out when it returns. Use one ::lh_os_terminal_t for a stream, from one thread;
 * it does not know what `printf` still holds.
 *
 * Not to be confused with `lh/core/console.h`, a registry of commands, which can answer
 * through this.
 *
 * @code{.c}
 * lh_os_terminal_t output;
 * lh_io_stream_t stream;
 *
 * lh_os_terminal_init(&output, lh_os_terminal_channel_output);
 * lh_os_terminal_get_stream(&output, &stream);
 * @endcode
 *
 * Requires ::LH_LIBRARY_OPTION_OS.
 */

#ifndef LH_OS_TERMINAL_H
#define LH_OS_TERMINAL_H

#include <lh/config/require.h>
#include <lh/core/io/stream.h>
#include <lh/os/system/fs/file/handle.h>
#include <lh/os/terminal/channel.h>
#include <lh/os/terminal/fields.h>
#include <lh/os/terminal/pending.h>

lh_config_require(LH_LIBRARY_OPTION_OS, "lh/os/terminal.h");

/**
 * @struct lh_os_terminal
 * @brief One standard stream.
 */
struct lh_os_terminal
{
    /** Members: ::lh_os_terminal_fields. */
    lh_os_terminal_fields(lh_os_system_fs_file_handle_t, lh_os_terminal_pending_t);
};
/** @copybrief lh_os_terminal */
typedef struct lh_os_terminal lh_os_terminal_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The native handle (level 1); ::LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID without a stream.
 *
 * @param self The stream; checked by ::lh_assert_runtime_ref.
 */
lh_os_system_fs_file_handle_t
lh_os_terminal_get_handle(const lh_os_terminal_t *self);

/**
 * @brief Store the native handle (level 1), for a terminal that is no standard stream.
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self   The stream; checked by ::lh_assert_runtime_ref.
 * @param handle The new value; it stays with the caller, who closes it.
 */
lh_void
lh_os_terminal_set_handle(lh_os_terminal_t *self, lh_os_system_fs_file_handle_t handle);

/**
 * @brief The character that is cut between two calls, to change in place (level 1).
 *
 * @param self The stream; checked by ::lh_assert_runtime_ref.
 * @return The member itself, never ::lh_null.
 */
lh_os_terminal_pending_t *
lh_os_terminal_get_pending_mut(lh_os_terminal_t *self);

/**
 * @brief Take the standard stream @p channel of this process.
 *
 * It does not fail; ::lh_os_terminal_is_open says whether the process has the stream.
 */
lh_void
lh_os_terminal_init(lh_os_terminal_t *self, lh_os_terminal_channel_t channel);

/**
 * @brief Whether there is a stream. A Windows program without a console has none.
 */
lh_bool_t
lh_os_terminal_is_open(const lh_os_terminal_t *self);

/**
 * @brief Whether a person sits behind the stream, and not a file or a pipe.
 */
lh_bool_t
lh_os_terminal_is_interactive(const lh_os_terminal_t *self);

/**
 * @brief Whether control sequences (`lh/core/terminal/`) work here: colours and the cursor.
 *
 * False for a file or a pipe, where they would be seen as rubbish.
 */
lh_bool_t
lh_os_terminal_has_sequences(const lh_os_terminal_t *self);

/**
 * @brief Ask for control sequences on an output, or give them up.
 *
 * Only a Windows console has anything to change. Its window keeps the setting after the
 * program, so put back what ::lh_os_terminal_has_sequences said before.
 *
 * @return Whether the terminal is now as asked; without them write plain text.
 */
lh_bool_t
lh_os_terminal_set_sequences(lh_os_terminal_t *self, lh_bool_t on);

/**
 * @brief ::lh_io_reader_read_fn over @p self (an ::lh_os_terminal_t *).
 *
 * Waits for the first bytes. A terminal hands a line over when it is finished.
 *
 * @return Bytes read, `0` at the end (Ctrl+D, or Ctrl+Z at the start of a line on Windows),
 *         ::LH_IO_PENDING when the stream was made non-blocking and has nothing, or a
 *         negative value on failure.
 */
lh_ssize_t
lh_os_terminal_read(lh_self_ptr self, lh_ptr buf, lh_usize_t size);

/**
 * @brief ::lh_io_writer_write_fn over @p self (an ::lh_os_terminal_t *).
 *
 * @return Bytes written, ::LH_IO_PENDING when the stream was made non-blocking and takes
 *         none now, or a negative value on failure.
 */
lh_ssize_t
lh_os_terminal_write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size);

/**
 * @brief The terminal as a stream. Input is only read, the other two are only written.
 *
 * @param self Terminal; must outlive the stream.
 * @param out  Receives the stream; must not be null.
 */
lh_void
lh_os_terminal_get_stream(lh_os_terminal_t *self, lh_io_stream_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_TERMINAL_H */
