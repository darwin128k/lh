/**
 * @file shared.c
 * @brief Apple implementation of the shared-image contract, using dyld and Mach-O.
 *
 * All handles stay native dlopen handles. Inspection pairs each temporary
 * RTLD_NOLOAD reference with dlclose; no global handle registry is needed.
 * Like dyld's indexed introspection API, image enumeration must not race
 * unrelated image loading/unloading in the same process.
 */

#include <lh/os/system/shared.h>

#include <lh/core/assert.h>
#include <lh/os/system/apple/shared/image.h>
#include <lh/os/system/error/capture.h>
#include <lh/os/system/str.h>

#include <dlfcn.h>
#include <errno.h>
#include <mach-o/dyld.h>
#include <mach/vm_prot.h>

lh_void
lh_os_system_shared_get_ext(lh_str_view_t *out)
{
    lh_assert_runtime_ref(out);
    *out = lh_str_view_lit(".dylib");
}

lh_os_system_shared_handle_t
lh_os_system_shared_open(lh_str_cptr path)
{
    lh_assert_runtime_ref(path);
    lh_ptr const handle = dlopen(path, RTLD_NOW);
    if (lh_null_eq(handle))
    {
        lh_os_system_error_capture();
    }
    return handle;
}

lh_bool_t
lh_os_system_shared_close(lh_os_system_shared_handle_t handle)
{
    return lh_os_system_error_check_zero(dlclose(handle));
}

lh_ptr
lh_os_system_shared_get_sym(lh_os_system_shared_handle_t handle, lh_str_cptr name)
{
    lh_assert_runtime_ref(name);
    lh_ptr const symbol = dlsym(handle, name);
    if (lh_null_eq(symbol))
    {
        lh_os_system_error_capture();
    }
    return symbol;
}

lh_os_system_shared_handle_t
lh_os_system_shared_get_executable(void)
{
    lh_ptr const handle = dlopen(lh_null, RTLD_NOW);
    if (lh_null_eq(handle))
    {
        lh_os_system_error_capture();
    }
    return handle;
}

lh_bool_t
lh_os_system_shared_get_code(lh_os_system_shared_handle_t handle, lh_ptr *begin, lh_usize_t *size)
{
    lh_assert_runtime_ref(begin);
    lh_assert_runtime_ref(size);
    uint32_t index;
    if (!lh_os_system_apple_shared_find_image(handle, &index))
    {
        return lh_bool_false;
    }
    const struct segment_command_64 *segment = (const struct segment_command_64 *)
        lh_os_system_apple_shared_find_command(_dyld_get_image_header(index), LC_SEGMENT_64,
                                               lh_null, VM_PROT_READ | VM_PROT_EXECUTE);
    if (lh_null_eq(segment) || segment->filesize == 0U || segment->filesize > segment->vmsize)
    {
        return lh_bool_false;
    }
    *begin = (lh_ptr)(uintptr_t)(segment->vmaddr + (uintptr_t)_dyld_get_image_vmaddr_slide(index));
    *size = (lh_usize_t)segment->filesize;
    return lh_bool_true;
}

lh_os_system_shared_handle_t
lh_os_system_shared_get_by_name(lh_str_cptr name)
{
    lh_assert_runtime_ref(name);
    lh_os_system_shared_handle_t handle = dlopen(name, RTLD_NOW | RTLD_NOLOAD);
    if (lh_null_eq(handle))
    {
        handle = lh_os_system_apple_shared_find_name(name);
    }
    if (lh_null_eq(handle))
    {
        errno = ENOENT;
        lh_os_system_error_capture();
    }
    return handle;
}

lh_bool_t
lh_os_system_shared_get_path(lh_os_system_shared_handle_t handle, lh_str_t *out)
{
    uint32_t index;
    if (!lh_os_system_apple_shared_find_image(handle, &index))
    {
        return lh_bool_false;
    }
    const char *path = _dyld_get_image_name(index);
    if (lh_null_eq(path))
    {
        errno = ENOENT;
        lh_os_system_error_capture();
        return lh_bool_false;
    }
    return lh_os_system_str_ptr_to_utf8(path, out);
}

lh_os_system_shared_handle_t
lh_os_system_shared_get_by_addr(lh_ptr addr)
{
    lh_assert_runtime_ref(addr);
    Dl_info info;
    if (dladdr(addr, &info) == 0)
    {
        errno = ENOENT;
        lh_os_system_error_capture();
        return lh_null;
    }
    if (info.dli_fbase == (const void *)_dyld_get_image_header(0U))
    {
        return lh_os_system_shared_get_executable();
    }
    if (lh_null_eq(info.dli_fname))
    {
        errno = ENOENT;
        lh_os_system_error_capture();
        return lh_null;
    }
    return lh_os_system_shared_get_by_name(info.dli_fname);
}

lh_ptr
lh_os_system_shared_get_local_sym(lh_os_system_shared_handle_t handle, lh_str_cptr name)
{
    uint32_t index;
    if (!lh_os_system_apple_shared_find_image(handle, &index))
    {
        return lh_null;
    }
    return lh_os_system_apple_shared_find_symbol(_dyld_get_image_header(index),
                                                 _dyld_get_image_vmaddr_slide(index), name);
}
