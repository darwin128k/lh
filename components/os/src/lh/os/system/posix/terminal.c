/**
 * @file terminal.c
 * @brief POSIX backend for `lh/os/system/terminal.h`: descriptors 0, 1 and 2.
 */

#include <lh/os/system/terminal.h>

#include <lh/core/attribute/unused.h>
#include <lh/core/char/map.h>
#include <lh/core/util/str/ptr.h>
#include <lh/os/system/env.h>
#include <lh/os/system/posix/terminal.h>

#include <errno.h>
#include <unistd.h>

lh_bool_t
lh_os_system_terminal_is_interrupted(lh_ssize_t result)
{
    return result < 0 && errno == EINTR ? lh_bool_true : lh_bool_false;
}

lh_ssize_t
lh_os_system_terminal_get_result(lh_ssize_t result)
{
    return result < 0 && (errno == EAGAIN || errno == EWOULDBLOCK) ? LH_OS_RESULT_PENDING : result;
}

lh_os_system_fs_file_handle_t
lh_os_system_terminal_get_handle(lh_os_terminal_channel_t channel)
{
    return lh_cast_static(lh_os_system_fs_file_handle_t, channel);
}

lh_bool_t
lh_os_system_terminal_is_interactive(lh_os_system_fs_file_handle_t handle)
{
    return isatty(lh_cast_static(int, handle)) != 0 ? lh_bool_true : lh_bool_false;
}

lh_bool_t
lh_os_system_terminal_has_sequences(lh_os_system_fs_file_handle_t handle)
{
    const lh_str_ptr kind = lh_os_system_env_get("TERM");

    return lh_os_system_terminal_is_interactive(handle) && !lh_ptr_is_null(kind) &&
                   kind[0] != lh_char_map_nul && !lh_str_ptr_equals(kind, "dumb", lh_bool_false)
               ? lh_bool_true
               : lh_bool_false;
}

lh_bool_t
lh_os_system_terminal_set_sequences(lh_os_system_fs_file_handle_t handle, lh_bool_t on)
{
    return lh_os_system_terminal_has_sequences(handle) == on ? lh_bool_true : lh_bool_false;
}

/* A resized window or a resumed job sends a signal, which is no reason to end a read. */

lh_ssize_t
lh_os_system_terminal_read(lh_os_system_fs_file_handle_t handle, lh_os_terminal_pending_t *pending,
                           lh_ptr buf, lh_usize_t size)
{
    lh_ssize_t result;

    LH_ATTRIBUTE_UNUSED(pending);
    do
    {
        result = lh_os_system_fs_file_read(handle, buf, size);
    } while (lh_os_system_terminal_is_interrupted(result));
    return lh_os_system_terminal_get_result(result);
}

lh_ssize_t
lh_os_system_terminal_write(lh_os_system_fs_file_handle_t handle, lh_os_terminal_pending_t *pending,
                            const lh_ptr buf, lh_usize_t size)
{
    lh_ssize_t result;

    LH_ATTRIBUTE_UNUSED(pending);
    do
    {
        result = lh_os_system_fs_file_write(handle, buf, size);
    } while (lh_os_system_terminal_is_interrupted(result));
    return lh_os_system_terminal_get_result(result);
}
