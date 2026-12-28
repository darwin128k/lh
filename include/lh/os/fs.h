/**
 * @file fs.h
 * @brief Portable filesystem facade over ::lh_os_fs_backend_t: ::lh_os_fs_t.
 *
 * Holds a non-owning pointer to a backend table and its opaque context.
 * Compiles and runs identically with or without an operating system: an
 * uninstalled backend or missing slot safely returns failure (`lh_null` / `-1` /
 * `lh_bool_false`).
 *
 * The native filesystem implementation lives in `<lh/os/fs/file.h>`,
 * `<lh/os/fs/dir.h>`, `<lh/os/fs/path.h>`, `<lh/os/fs/stat.h>`, and
 * `<lh/os/fs/backend/system.h>`.
 */

#ifndef LH_OS_FS_H
#define LH_OS_FS_H

#include <lh/os/fs/backend.h>
#include <lh/os/fs/fields.h>

/**
 * @struct lh_os_fs
 * @brief Non-owning handle pairing a filesystem backend table with its context.
 */
struct lh_os_fs
{
    /** Members: ::lh_os_fs_fields. */
    lh_os_fs_fields(lh_os_fs_backend_t, lh_ptr);
};
/** @copybrief lh_os_fs */
typedef struct lh_os_fs lh_os_fs_t;

LH_COMPILER_EXTERN_C_BEGIN

const lh_os_fs_backend_t *
lh_os_fs_get_backend(const lh_os_fs_t *self);

lh_void
lh_os_fs_set_backend(lh_os_fs_t *self, const lh_os_fs_backend_t *backend);

lh_ptr
lh_os_fs_get_context(const lh_os_fs_t *self);

lh_void
lh_os_fs_set_context(lh_os_fs_t *self, lh_ptr context);

lh_void
lh_os_fs_init(lh_os_fs_t *self, const lh_os_fs_backend_t *backend, lh_ptr context);

lh_ptr
lh_os_fs_open(const lh_os_fs_t *self, const lh_char_t *path, lh_fs_file_mode_t mode);

lh_void
lh_os_fs_close(const lh_os_fs_t *self, lh_ptr handle);

lh_ssize_t
lh_os_fs_read(const lh_os_fs_t *self, lh_ptr handle, lh_ptr buf, lh_usize_t size);

lh_ssize_t
lh_os_fs_write(const lh_os_fs_t *self, lh_ptr handle, const lh_void *buf, lh_usize_t size);

lh_bool_t
lh_os_fs_remove(const lh_os_fs_t *self, const lh_char_t *path);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FS_H */
