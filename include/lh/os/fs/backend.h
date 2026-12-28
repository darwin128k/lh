/**
 * @file backend.h
 * @brief The contract under portable file access: ::lh_os_fs_backend_t.
 */

#ifndef LH_OS_FS_BACKEND_H
#define LH_OS_FS_BACKEND_H

#include <lh/os/fs/backend/close/fn.h>
#include <lh/os/fs/backend/fields.h>
#include <lh/os/fs/backend/open/fn.h>
#include <lh/os/fs/backend/read/fn.h>
#include <lh/os/fs/backend/remove/fn.h>
#include <lh/os/fs/backend/write/fn.h>

/**
 * @struct lh_os_fs_backend
 * @brief The slots a filesystem backend fills.
 */
struct lh_os_fs_backend
{
    /** Members: ::lh_os_fs_backend_fields. */
    lh_os_fs_backend_fields(lh_os_fs_backend_open_fn, lh_os_fs_backend_close_fn,
                            lh_os_fs_backend_read_fn, lh_os_fs_backend_write_fn,
                            lh_os_fs_backend_remove_fn);
};
/** @copybrief lh_os_fs_backend */
typedef struct lh_os_fs_backend lh_os_fs_backend_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_os_fs_backend_open_fn *
lh_os_fs_backend_get_open(const lh_os_fs_backend_t *self);

lh_void
lh_os_fs_backend_set_open(lh_os_fs_backend_t *self, lh_os_fs_backend_open_fn *fn);

lh_os_fs_backend_close_fn *
lh_os_fs_backend_get_close(const lh_os_fs_backend_t *self);

lh_void
lh_os_fs_backend_set_close(lh_os_fs_backend_t *self, lh_os_fs_backend_close_fn *fn);

lh_os_fs_backend_read_fn *
lh_os_fs_backend_get_read(const lh_os_fs_backend_t *self);

lh_void
lh_os_fs_backend_set_read(lh_os_fs_backend_t *self, lh_os_fs_backend_read_fn *fn);

lh_os_fs_backend_write_fn *
lh_os_fs_backend_get_write(const lh_os_fs_backend_t *self);

lh_void
lh_os_fs_backend_set_write(lh_os_fs_backend_t *self, lh_os_fs_backend_write_fn *fn);

lh_os_fs_backend_remove_fn *
lh_os_fs_backend_get_remove(const lh_os_fs_backend_t *self);

lh_void
lh_os_fs_backend_set_remove(lh_os_fs_backend_t *self, lh_os_fs_backend_remove_fn *fn);

/**
 * @brief Clear all slots of @p self to ::lh_null (level 2).
 */
lh_void
lh_os_fs_backend_init(lh_os_fs_backend_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FS_BACKEND_H */
