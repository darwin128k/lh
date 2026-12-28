/**
 * @file fn.h
 * @brief Function type ::lh_os_fs_backend_write_fn.
 */

#ifndef LH_OS_FS_BACKEND_WRITE_FN_H
#define LH_OS_FS_BACKEND_WRITE_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_fs_backend_write_fn
 * @brief Write up to @p size bytes from @p buf to @p handle.
 *
 * @return Bytes written, or `-1` on error.
 */
typedef lh_ssize_t(lh_os_fs_backend_write_fn)(lh_ptr context, lh_ptr handle, const lh_void *buf,
                                              lh_usize_t size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FS_BACKEND_WRITE_FN_H */
