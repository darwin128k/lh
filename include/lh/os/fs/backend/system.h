/**
 * @file system.h
 * @brief The system backend of ::lh_os_fs_backend_t over `lh/os/fs/file.h`.
 *
 * Requires ::LH_LIBRARY_OPTION_OS.
 */

#ifndef LH_OS_FS_BACKEND_SYSTEM_H
#define LH_OS_FS_BACKEND_SYSTEM_H

#include <lh/config/require.h>
#include <lh/os/fs/backend.h>

lh_config_require(LH_LIBRARY_OPTION_OS, "lh/os/fs/backend/system.h");

LH_COMPILER_EXTERN_C_BEGIN

lh_ptr
lh_os_fs_backend_system_open(lh_ptr context, const lh_char_t *path, lh_fs_file_mode_t mode);

lh_void
lh_os_fs_backend_system_close(lh_ptr context, lh_ptr handle);

lh_ssize_t
lh_os_fs_backend_system_read(lh_ptr context, lh_ptr handle, lh_ptr buf, lh_usize_t size);

lh_ssize_t
lh_os_fs_backend_system_write(lh_ptr context, lh_ptr handle, const lh_void *buf, lh_usize_t size);

lh_bool_t
lh_os_fs_backend_system_remove(lh_ptr context, const lh_char_t *path);

/**
 * @brief Populate @p backend with the system filesystem slots.
 */
lh_void
lh_os_fs_backend_system_init(lh_os_fs_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FS_BACKEND_SYSTEM_H */
