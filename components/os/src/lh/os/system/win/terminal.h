/**
 * @file terminal.h
 * @brief Backend-private: a Windows console, which speaks UTF-16.
 */

#ifndef LH_SRC_OS_SYSTEM_WIN_TERMINAL_H
#define LH_SRC_OS_SYSTEM_WIN_TERMINAL_H

#include <lh/core/compiler/extern/c.h>
#include <lh/os/system/fs/file/handle.h>
#include <lh/os/system/win/kernel32.h>

/** How many UTF-16 units, or bytes of UTF-8 text, go through one call. */
#define LH_OS_SYSTEM_WIN_TERMINAL_CHUNK 256U

/** The most bytes of UTF-8 that one UTF-16 unit becomes; a pair becomes four. */
#define LH_OS_SYSTEM_WIN_TERMINAL_UNIT_BYTES 3U

/** Ctrl+Z, which ends the input when a line starts with it. */
#define LH_OS_SYSTEM_WIN_TERMINAL_END 0x1AU

LH_COMPILER_EXTERN_C_BEGIN

/** Whether @p unit is the first half of a character that takes two units. */
lh_bool_t
lh_os_system_terminal_is_high(lh_wchar_t unit);

/** Write all @p count @p units to the console. False when it failed. */
lh_bool_t
lh_os_system_terminal_write_units(lh_os_system_win_handle_t console, const lh_wchar_t *units,
                                  lh_usize_t count);

/**
 * @brief Read up to @p count units of a line, waiting for the first.
 * @param got Receives how many came; `0` is the end.
 * @return False when it failed.
 */
lh_bool_t
lh_os_system_terminal_read_units(lh_os_system_win_handle_t console, lh_wchar_t *units,
                                 lh_usize_t count, lh_usize_t *got);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_WIN_TERMINAL_H */
