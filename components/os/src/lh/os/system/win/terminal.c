/**
 * @file terminal.c
 * @brief Win32 backend for `lh/os/system/terminal.h`: a console in UTF-16, or a file.
 *
 * `WriteFile` to a console goes through its code page, which is not UTF-8 unless somebody
 * set it for every program in the window, and `ReadFile` loses what is not ASCII even then.
 */

#include <lh/os/system/terminal.h>

#include <lh/core/attribute/unused.h>
#include <lh/core/math.h>
#include <lh/core/memory/std.h>
#include <lh/core/str/utf8.h>
#include <lh/core/util/return.h>
#include <lh/os/system/error/capture.h>
#include <lh/os/system/win/terminal.h>

lh_bool_t
lh_os_system_terminal_is_high(lh_wchar_t unit)
{
    return unit >= 0xD800U && unit <= 0xDBFFU ? lh_bool_true : lh_bool_false;
}

lh_os_system_fs_file_handle_t
lh_os_system_terminal_get_handle(lh_os_terminal_channel_t channel)
{
    /* STD_INPUT_HANDLE, STD_OUTPUT_HANDLE and STD_ERROR_HANDLE are -10, -11 and -12. */
    const lh_os_system_win_handle_t handle = GetStdHandle(
        LH_OS_SYSTEM_WIN_STD_INPUT_HANDLE - lh_cast_static(lh_os_system_win_dword_t, channel));

    return lh_ptr_is_null(handle) ? LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID
                                  : lh_cast_reinterpret(lh_os_system_fs_file_handle_t, handle);
}

lh_bool_t
lh_os_system_terminal_is_interactive(lh_os_system_fs_file_handle_t handle)
{
    lh_os_system_win_dword_t mode;

    return GetConsoleMode(lh_cast_reinterpret(lh_os_system_win_handle_t, handle),
                          lh_addr_of(mode)) != 0
               ? lh_bool_true
               : lh_bool_false;
}

lh_bool_t
lh_os_system_terminal_has_sequences(lh_os_system_fs_file_handle_t handle)
{
    lh_os_system_win_dword_t mode;

    return GetConsoleMode(lh_cast_reinterpret(lh_os_system_win_handle_t, handle),
                          lh_addr_of(mode)) != 0 &&
                   (mode & LH_OS_SYSTEM_WIN_ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0UL
               ? lh_bool_true
               : lh_bool_false;
}

lh_bool_t
lh_os_system_terminal_set_sequences(lh_os_system_fs_file_handle_t handle, lh_bool_t on)
{
    const lh_os_system_win_handle_t console =
        lh_cast_reinterpret(lh_os_system_win_handle_t, handle);
    lh_os_system_win_dword_t mode;

    /* Nothing that is no console has sequences, so "off" is true there already. */
    lh_return_if(GetConsoleMode(console, lh_addr_of(mode)) == 0, on ? lh_bool_false : lh_bool_true);
    mode = on ? mode | LH_OS_SYSTEM_WIN_ENABLE_VIRTUAL_TERMINAL_PROCESSING
              : mode & ~LH_OS_SYSTEM_WIN_ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    if (SetConsoleMode(console, mode) == 0)
    {
        lh_os_system_error_capture();
        return lh_bool_false;
    }
    return lh_bool_true;
}

lh_bool_t
lh_os_system_terminal_write_units(lh_os_system_win_handle_t console, const lh_wchar_t *units,
                                  lh_usize_t count)
{
    while (count > 0U)
    {
        lh_os_system_win_dword_t put = 0UL;

        if (WriteConsoleW(console, units, lh_cast_static(lh_os_system_win_dword_t, count),
                          lh_addr_of(put), lh_null) == 0 ||
            put == 0UL)
        {
            lh_os_system_error_capture();
            return lh_bool_false;
        }
        units += put;
        count -= put;
    }
    return lh_bool_true;
}

lh_bool_t
lh_os_system_terminal_read_units(lh_os_system_win_handle_t console, lh_wchar_t *units,
                                 lh_usize_t count, lh_usize_t *got)
{
    lh_os_system_win_dword_t read;

    do
    {
        read = 0UL;
        /* Ctrl+C is a success that read nothing and says so in the last error. The program
           decides what it means, in its handler; if it lives on, the read goes on. */
        SetLastError(0UL);
        if (ReadConsoleW(console, units, lh_cast_static(lh_os_system_win_dword_t, count),
                         lh_addr_of(read), lh_null) == 0)
        {
            lh_os_system_error_capture();
            return lh_bool_false;
        }
    } while (read == 0UL && GetLastError() == LH_OS_SYSTEM_WIN_ERROR_OPERATION_ABORTED);
    lh_ptr_deref(got) = read;
    return lh_bool_true;
}

lh_ssize_t
lh_os_system_terminal_read(lh_os_system_fs_file_handle_t handle, lh_os_terminal_pending_t *pending,
                           lh_ptr buf, lh_usize_t size)
{
    const lh_os_system_win_handle_t console =
        lh_cast_reinterpret(lh_os_system_win_handle_t, handle);

    lh_return_if(size == 0U, 0);
    lh_return_ifn(lh_os_system_terminal_is_interactive(handle),
                  lh_os_system_fs_file_read(handle, buf, size));

    const lh_usize_t held = lh_os_terminal_pending_take(pending, lh_ptr_cast(lh_char_t, buf), size);

    lh_return_if(held > 0U, lh_cast_static(lh_ssize_t, held));

    /* One unit is left free for the second half of a pair. */
    lh_wchar_t units[LH_OS_SYSTEM_WIN_TERMINAL_CHUNK];
    const lh_usize_t room = lh_math_clamp(size / LH_OS_SYSTEM_WIN_TERMINAL_UNIT_BYTES, 1U,
                                          LH_OS_SYSTEM_WIN_TERMINAL_CHUNK - 1U);
    lh_usize_t count;

    lh_return_ifn(lh_os_system_terminal_read_units(console, units, room, lh_addr_of(count)),
                  LH_OS_RESULT_INVALID);
    lh_return_if(count == 0U || units[0] == LH_OS_SYSTEM_WIN_TERMINAL_END, 0);
    if (lh_os_system_terminal_is_high(units[count - 1U]))
    {
        lh_usize_t more;

        lh_return_ifn(
            lh_os_system_terminal_read_units(console, units + count, 1U, lh_addr_of(more)),
            LH_OS_RESULT_INVALID);
        count += more;
    }

    /* Only what does not fit into a very small buffer waits, less than one character. */
    lh_char_t text[LH_OS_SYSTEM_WIN_TERMINAL_CHUNK * LH_OS_SYSTEM_WIN_TERMINAL_UNIT_BYTES];
    const lh_int_t length =
        WideCharToMultiByte(LH_OS_SYSTEM_WIN_CP_UTF8, 0UL, units, lh_cast_static(lh_int_t, count),
                            text, lh_cast_static(lh_int_t, sizeof(text)), lh_null, lh_null);

    if (length <= 0)
    {
        lh_os_system_error_capture();
        return LH_OS_RESULT_INVALID;
    }
    const lh_usize_t bytes = lh_cast_static(lh_usize_t, length);
    const lh_usize_t given = lh_math_min(bytes, size);

    LH_ATTRIBUTE_UNUSED(lh_memory_std_copy(buf, text, given));
    lh_os_terminal_pending_put(pending, text + given, bytes - given);
    return lh_cast_static(lh_ssize_t, given);
}

lh_ssize_t
lh_os_system_terminal_write(lh_os_system_fs_file_handle_t handle, lh_os_terminal_pending_t *pending,
                            const lh_ptr buf, lh_usize_t size)
{
    lh_return_ifn(lh_os_system_terminal_is_interactive(handle),
                  lh_os_system_fs_file_write(handle, buf, size));

    const lh_char_t *from = lh_ptr_cast(const lh_char_t, buf);

    for (lh_usize_t taken = 0U; taken < size;)
    {
        lh_char_t text[LH_OS_SYSTEM_WIN_TERMINAL_CHUNK];
        lh_wchar_t units[LH_OS_SYSTEM_WIN_TERMINAL_CHUNK];
        const lh_usize_t held = lh_os_terminal_pending_take(pending, text, sizeof(text));
        const lh_usize_t part = lh_math_min(size - taken, sizeof(text) - held);

        LH_ATTRIBUTE_UNUSED(lh_memory_std_copy(text + held, from + taken, part));
        taken += part;

        const lh_usize_t unfinished = lh_str_utf8_get_unfinished_size(text, held + part);
        const lh_usize_t length = held + part - unfinished;

        lh_os_terminal_pending_put(pending, text + length, unfinished);
        if (length > 0U)
        {
            /* No MB_ERR_INVALID_CHARS: bytes that are not UTF-8 show as U+FFFD, they do not
               keep the rest of the text from the reader. */
            const lh_int_t count = MultiByteToWideChar(
                LH_OS_SYSTEM_WIN_CP_UTF8, 0UL, text, lh_cast_static(lh_int_t, length), units,
                lh_cast_static(lh_int_t, LH_OS_SYSTEM_WIN_TERMINAL_CHUNK));

            lh_return_ifn(lh_os_system_terminal_write_units(
                              lh_cast_reinterpret(lh_os_system_win_handle_t, handle), units,
                              lh_cast_static(lh_usize_t, count)),
                          LH_OS_RESULT_INVALID);
        }
    }
    return lh_cast_static(lh_ssize_t, size);
}
