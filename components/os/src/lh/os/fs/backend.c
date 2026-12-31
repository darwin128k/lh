/**
 * @file backend.c
 * @brief Implementation of `lh/os/fs/backend.h`.
 */

#include <lh/os/fs/backend.h>

#include <lh/core/assert/runtime.h>

lh_os_fs_backend_open_fn *
lh_os_fs_backend_get_open(const lh_os_fs_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->open;
}

lh_void
lh_os_fs_backend_set_open(lh_os_fs_backend_t *self, lh_os_fs_backend_open_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->open = fn;
}

lh_os_fs_backend_close_fn *
lh_os_fs_backend_get_close(const lh_os_fs_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->close;
}

lh_void
lh_os_fs_backend_set_close(lh_os_fs_backend_t *self, lh_os_fs_backend_close_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->close = fn;
}

lh_os_fs_backend_read_fn *
lh_os_fs_backend_get_read(const lh_os_fs_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->read;
}

lh_void
lh_os_fs_backend_set_read(lh_os_fs_backend_t *self, lh_os_fs_backend_read_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->read = fn;
}

lh_os_fs_backend_write_fn *
lh_os_fs_backend_get_write(const lh_os_fs_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->write;
}

lh_void
lh_os_fs_backend_set_write(lh_os_fs_backend_t *self, lh_os_fs_backend_write_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->write = fn;
}

lh_os_fs_backend_remove_fn *
lh_os_fs_backend_get_remove(const lh_os_fs_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->remove;
}

lh_void
lh_os_fs_backend_set_remove(lh_os_fs_backend_t *self, lh_os_fs_backend_remove_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->remove = fn;
}

lh_void
lh_os_fs_backend_init(lh_os_fs_backend_t *self)
{
    lh_os_fs_backend_set_open(self, lh_null);
    lh_os_fs_backend_set_close(self, lh_null);
    lh_os_fs_backend_set_read(self, lh_null);
    lh_os_fs_backend_set_write(self, lh_null);
    lh_os_fs_backend_set_remove(self, lh_null);
}
