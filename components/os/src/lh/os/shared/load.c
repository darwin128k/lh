/**
 * @file load.c
 * @brief Native image acquisition and release behind the common model.
 */

#include <lh/os/shared/load.h>
#include <lh/os/fs/path.h>
#include <lh/os/system/shared.h>

lh_loader_state_t
lh_os_shared_load_state(const lh_self_ptr self)
{
    return lh_os_shared_is_open(self) ? lh_loader_state_prepared : lh_loader_state_empty;
}

lh_bool_t
lh_os_shared_load_prepare(lh_self_ptr self, const lh_ptr request)
{
    lh_os_shared_t *image = self;
    const lh_fs_path_t *path = request;
    if (lh_null_eq(path) || !lh_os_shared_is_free(image))
    {
        return lh_bool_false;
    }
    lh_str_t buf;
    lh_str_cptr const cstr = lh_os_fs_path_to_cstr(path, lh_addr_of(buf));
    const lh_os_system_shared_handle_t handle =
        lh_null_eq(cstr) ? LH_OS_SYSTEM_SHARED_HANDLE_INVALID : lh_os_system_shared_open(cstr);
    lh_str_deinit(lh_addr_of(buf));
    if (lh_null_eq(handle))
    {
        return lh_bool_false;
    }
    lh_os_shared_set_handle(image, handle);
    lh_fs_path_assign(lh_os_shared_get_path_mut(image), path);
    return lh_bool_true;
}

lh_bool_t
lh_os_shared_load_release(lh_self_ptr self)
{
    lh_os_shared_t *image = self;
    if (!lh_os_shared_is_open(image))
    {
        return lh_bool_true;
    }
    const lh_bool_t ok = lh_os_system_shared_close(lh_os_shared_get_handle(image));
    lh_os_shared_set_handle(image, LH_OS_SYSTEM_SHARED_HANDLE_INVALID);
    return ok;
}

const lh_loader_backend_t *
lh_os_shared_load_get_backend(void)
{
    static const lh_loader_backend_t backend = {
        lh_os_shared_load_state,   lh_os_shared_load_prepare, lh_null, lh_null,
        lh_os_shared_load_release,
    };
    return &backend;
}
