/**
 * @file system.c
 * @brief Implementation of `lh/os/fs/backend/system.h`.
 */

#include <lh/os/fs/backend/system.h>

#include <lh/core/attribute/unused.h>
#include <lh/core/cast/static.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/addr.h>
#include <lh/core/util/return.h>
#include <lh/os/fs/file.h>
#include <lh/os/system/fs/path.h>

lh_ptr
lh_os_fs_backend_system_open(lh_ptr context, const lh_char_t *path, lh_fs_file_mode_t mode)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_return_if(lh_null_eq(path), lh_null);

    lh_os_fs_file_t *file =
        lh_ptr_rcast(lh_os_fs_file_t, lh_runtime_allocator_try_alloc(sizeof(lh_os_fs_file_t)));

    lh_return_if(lh_null_eq(file), lh_null);
    lh_os_fs_file_init(file);
    if (!lh_os_fs_file_open_cstr(file, lh_cast_static(lh_str_ptr, (lh_ptr)path), mode))
    {
        lh_os_fs_file_deinit(file);
        lh_runtime_allocator_free(file);
        return lh_null;
    }
    return file;
}

lh_void
lh_os_fs_backend_system_close(lh_ptr context, lh_ptr handle)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_return_if(lh_null_eq(handle));

    lh_os_fs_file_t *file = lh_ptr_rcast(lh_os_fs_file_t, handle);

    lh_os_fs_file_deinit(file);
    lh_runtime_allocator_free(file);
}

lh_ssize_t
lh_os_fs_backend_system_read(lh_ptr context, lh_ptr handle, lh_ptr buf, lh_usize_t size)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_fs_file_read(handle, buf, size);
}

lh_ssize_t
lh_os_fs_backend_system_write(lh_ptr context, lh_ptr handle, const lh_void *buf, lh_usize_t size)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_fs_file_write(handle, lh_cast_static(const lh_ptr, (lh_ptr)buf), size);
}

lh_bool_t
lh_os_fs_backend_system_remove(lh_ptr context, const lh_char_t *path)
{
    LH_ATTRIBUTE_UNUSED(context);
    lh_return_if(lh_null_eq(path), lh_bool_false);

    lh_fs_path_t fs_path;
    lh_str_view_t view;

    lh_fs_path_init(lh_addr_of(fs_path));
    lh_str_view_init(lh_addr_of(view), lh_cast_static(lh_str_ptr, (lh_ptr)path));
    lh_fs_path_set(lh_addr_of(fs_path), view, lh_os_system_fs_path_style_native());

    const lh_bool_t ok = lh_os_fs_file_remove(lh_addr_of(fs_path));

    lh_fs_path_deinit(lh_addr_of(fs_path));
    return ok;
}

lh_void
lh_os_fs_backend_system_init(lh_os_fs_backend_t *backend)
{
    lh_os_fs_backend_init(backend);
    lh_os_fs_backend_set_open(backend, lh_os_fs_backend_system_open);
    lh_os_fs_backend_set_close(backend, lh_os_fs_backend_system_close);
    lh_os_fs_backend_set_read(backend, lh_os_fs_backend_system_read);
    lh_os_fs_backend_set_write(backend, lh_os_fs_backend_system_write);
    lh_os_fs_backend_set_remove(backend, lh_os_fs_backend_system_remove);
}
