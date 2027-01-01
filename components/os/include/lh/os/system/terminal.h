/**
 * @file terminal.h
 * @brief Kernel primitives on the standard streams of the process.
 *
 * A standard stream is a file handle, so its type is ::lh_os_system_fs_file_handle_t and a
 * redirected one is read and written as a file is (`lh/os/system/fs/file.h`). A terminal is
 * the other case: a Windows console takes UTF-16 (`ReadConsoleW` / `WriteConsoleW`), and
 * here it becomes UTF-8 bytes, which a POSIX terminal speaks already.
 *
 * On failure the native reason is in ::lh_os_system_last_error.
 *
 * Requires ::LH_LIBRARY_OPTION_OS.
 */

#ifndef LH_OS_SYSTEM_TERMINAL_H
#define LH_OS_SYSTEM_TERMINAL_H

#include <lh/config/require.h>
#include <lh/os/system/fs/file.h>
#include <lh/os/terminal/channel.h>
#include <lh/os/terminal/pending.h>

lh_config_require(LH_LIBRARY_OPTION_OS, "lh/os/system/terminal.h");

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The handle of a standard stream. It belongs to the process: do not close it.
 *
 * @return The handle, or ::LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID when the process has no such
 *         stream, as a Windows program without a console.
 */
lh_os_system_fs_file_handle_t
lh_os_system_terminal_get_handle(lh_os_terminal_channel_t channel);

/**
 * @brief Whether a person sits behind @p handle, and not a file, a pipe or nothing.
 *
 * On Windows this says whether it is a console. A terminal window that is no console, such
 * as mintty, gives its programs a pipe and is not recognized.
 */
lh_bool_t
lh_os_system_terminal_is_interactive(lh_os_system_fs_file_handle_t handle);

/**
 * @brief Whether @p handle is a terminal that understands control sequences.
 *
 * On Windows it is a mode of the console, off in an old one until a program asks. On POSIX
 * every terminal does, except one whose environment says `TERM=dumb` or nothing.
 */
lh_bool_t
lh_os_system_terminal_has_sequences(lh_os_system_fs_file_handle_t handle);

/**
 * @brief Let a Windows console understand control sequences, or stop it.
 *
 * @return Whether the terminal is now as asked. A console before Windows 10 cannot, and a
 *         POSIX terminal cannot be changed.
 */
lh_bool_t
lh_os_system_terminal_set_sequences(lh_os_system_fs_file_handle_t handle, lh_bool_t on);

/**
 * @brief Read up to @p size bytes, waiting for the first.
 *
 * @param handle  The stream.
 * @param pending What did not fit into @p buf the last time; used for a Windows console.
 * @param buf     Where to.
 * @param size    Room in @p buf.
 * @return Bytes read, `0` at the end, ::LH_OS_RESULT_PENDING when the stream was made
 *         non-blocking and has nothing, or ::LH_OS_RESULT_INVALID on failure.
 */
lh_ssize_t
lh_os_system_terminal_read(lh_os_system_fs_file_handle_t handle, lh_os_terminal_pending_t *pending,
                           lh_ptr buf, lh_usize_t size);

/**
 * @brief Write @p size bytes of UTF-8 text.
 *
 * @param handle  The stream.
 * @param pending A character that the last piece cut; used for a Windows console.
 * @param buf     The text. A redirected stream takes any bytes.
 * @param size    How many.
 * @return Bytes taken, ::LH_OS_RESULT_PENDING when the stream was made non-blocking and
 *         takes none now, or ::LH_OS_RESULT_INVALID on failure.
 */
lh_ssize_t
lh_os_system_terminal_write(lh_os_system_fs_file_handle_t handle, lh_os_terminal_pending_t *pending,
                            const lh_ptr buf, lh_usize_t size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_SYSTEM_TERMINAL_H */
