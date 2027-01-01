/**
 * @file terminal.c
 * @brief ::lh_os_terminal_t over `lh/os/system/terminal.h`.
 */

#include <lh/os/terminal.h>

#include <lh/core/assert/runtime.h>
#include <lh/os/system/terminal.h>

lh_os_system_fs_file_handle_t
lh_os_terminal_get_handle(const lh_os_terminal_t *self)
{
    lh_assert_runtime_ref(self);
    return self->handle;
}

lh_void
lh_os_terminal_set_handle(lh_os_terminal_t *self, lh_os_system_fs_file_handle_t handle)
{
    lh_assert_runtime_ref(self);
    self->handle = handle;
}

lh_os_terminal_pending_t *
lh_os_terminal_get_pending_mut(lh_os_terminal_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->pending);
}

lh_void
lh_os_terminal_init(lh_os_terminal_t *self, lh_os_terminal_channel_t channel)
{
    lh_os_terminal_set_handle(self, lh_os_system_terminal_get_handle(channel));
    lh_os_terminal_pending_init(lh_os_terminal_get_pending_mut(self));
}

lh_bool_t
lh_os_terminal_is_open(const lh_os_terminal_t *self)
{
    return lh_os_terminal_get_handle(self) != LH_OS_SYSTEM_FS_FILE_HANDLE_INVALID ? lh_bool_true
                                                                                  : lh_bool_false;
}

lh_bool_t
lh_os_terminal_is_interactive(const lh_os_terminal_t *self)
{
    return lh_os_system_terminal_is_interactive(lh_os_terminal_get_handle(self));
}

lh_bool_t
lh_os_terminal_has_sequences(const lh_os_terminal_t *self)
{
    return lh_os_system_terminal_has_sequences(lh_os_terminal_get_handle(self));
}

lh_bool_t
lh_os_terminal_set_sequences(lh_os_terminal_t *self, lh_bool_t on)
{
    return lh_os_system_terminal_set_sequences(lh_os_terminal_get_handle(self), on);
}

lh_ssize_t
lh_os_terminal_read(lh_self_ptr self, lh_ptr buf, lh_usize_t size)
{
    lh_os_terminal_t *terminal = lh_ptr_cast(lh_os_terminal_t, self);

    return lh_os_system_terminal_read(lh_os_terminal_get_handle(terminal),
                                      lh_os_terminal_get_pending_mut(terminal), buf, size);
}

lh_ssize_t
lh_os_terminal_write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
{
    lh_os_terminal_t *terminal = lh_ptr_cast(lh_os_terminal_t, self);

    return lh_os_system_terminal_write(lh_os_terminal_get_handle(terminal),
                                       lh_os_terminal_get_pending_mut(terminal), buf, size);
}

lh_void
lh_os_terminal_get_stream(lh_os_terminal_t *self, lh_io_stream_t *out)
{
    lh_assert_runtime_ref(out);
    lh_assert_runtime_ref(self);

    lh_io_reader_t reader;

    lh_io_reader_init(lh_addr_of(reader), lh_os_terminal_read, self);
    lh_io_writer_t writer;

    lh_io_writer_init(lh_addr_of(writer), lh_os_terminal_write, self);
    lh_io_stream_init(out, lh_addr_of(reader), lh_addr_of(writer));
}
