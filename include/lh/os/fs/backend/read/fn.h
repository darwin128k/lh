/**
 * @file fn.h
 * @brief Function type ::lh_os_fs_backend_read_fn.
 */

#ifndef LH_OS_FS_BACKEND_READ_FN_H
#define LH_OS_FS_BACKEND_READ_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_fs_backend_read_fn
 * @brief Read up to @p size bytes from @p handle into @p buf.
 *
 * @return Bytes read (`0` at EOF), or `-1` on error.
 */
typedef lh_ssize_t(lh_os_fs_backend_read_fn)(lh_ptr context, lh_ptr handle, lh_ptr buf,
                                             lh_usize_t size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FS_BACKEND_READ_FN_H */
