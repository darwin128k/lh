/**
 * @file fs.c
 * @brief Implementation of `lh/os/fs.h`.
 */

#include <lh/os/fs.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_os_fs_backend_t *
lh_os_fs_get_backend(const lh_os_fs_t *self)
{
    lh_assert_runtime_ref(self);
    return self->backend;
}

lh_void
lh_os_fs_set_backend(lh_os_fs_t *self, const lh_os_fs_backend_t *backend)
{
    lh_assert_runtime_ref(self);
    self->backend = backend;
}

lh_ptr
lh_os_fs_get_context(const lh_os_fs_t *self)
{
    lh_assert_runtime_ref(self);
    return self->context;
}

lh_void
lh_os_fs_set_context(lh_os_fs_t *self, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->context = context;
}

lh_void
lh_os_fs_init(lh_os_fs_t *self, const lh_os_fs_backend_t *backend, lh_ptr context)
{
    lh_os_fs_set_backend(self, backend);
    lh_os_fs_set_context(self, context);
}

lh_ptr
lh_os_fs_open(const lh_os_fs_t *self, const lh_char_t *path, lh_fs_file_mode_t mode)
{
    const lh_os_fs_backend_t *backend = lh_os_fs_get_backend(self);

    lh_return_if(lh_null_eq(backend) || lh_null_eq(path), lh_null);

    lh_os_fs_backend_open_fn *fn = lh_os_fs_backend_get_open(backend);

    lh_return_if(lh_null_eq(fn), lh_null);
    return fn(lh_os_fs_get_context(self), path, mode);
}

lh_void
lh_os_fs_close(const lh_os_fs_t *self, lh_ptr handle)
{
    const lh_os_fs_backend_t *backend = lh_os_fs_get_backend(self);

    lh_return_if(lh_null_eq(backend) || lh_null_eq(handle));

    lh_os_fs_backend_close_fn *fn = lh_os_fs_backend_get_close(backend);

    lh_return_if(lh_null_eq(fn));
    fn(lh_os_fs_get_context(self), handle);
}

lh_ssize_t
lh_os_fs_read(const lh_os_fs_t *self, lh_ptr handle, lh_ptr buf, lh_usize_t size)
{
    const lh_os_fs_backend_t *backend = lh_os_fs_get_backend(self);

    lh_return_if(lh_null_eq(backend) || lh_null_eq(handle) || lh_null_eq(buf), -1);

    lh_os_fs_backend_read_fn *fn = lh_os_fs_backend_get_read(backend);

    lh_return_if(lh_null_eq(fn), -1);
    return fn(lh_os_fs_get_context(self), handle, buf, size);
}

lh_ssize_t
lh_os_fs_write(const lh_os_fs_t *self, lh_ptr handle, const lh_void *buf, lh_usize_t size)
{
    const lh_os_fs_backend_t *backend = lh_os_fs_get_backend(self);

    lh_return_if(lh_null_eq(backend) || lh_null_eq(handle) || lh_null_eq(buf), -1);

    lh_os_fs_backend_write_fn *fn = lh_os_fs_backend_get_write(backend);

    lh_return_if(lh_null_eq(fn), -1);
    return fn(lh_os_fs_get_context(self), handle, buf, size);
}

lh_bool_t
lh_os_fs_remove(const lh_os_fs_t *self, const lh_char_t *path)
{
    const lh_os_fs_backend_t *backend = lh_os_fs_get_backend(self);

    lh_return_if(lh_null_eq(backend) || lh_null_eq(path), lh_bool_false);

    lh_os_fs_backend_remove_fn *fn = lh_os_fs_backend_get_remove(backend);

    lh_return_if(lh_null_eq(fn), lh_bool_false);
    return fn(lh_os_fs_get_context(self), path);
}
