/**
 * @file fn.h
 * @brief Function type ::lh_os_fs_backend_close_fn.
 */

#ifndef LH_OS_FS_BACKEND_CLOSE_FN_H
#define LH_OS_FS_BACKEND_CLOSE_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_fs_backend_close_fn
 * @brief Close an open file @p handle returned by ::lh_os_fs_backend_open_fn.
 */
typedef lh_void(lh_os_fs_backend_close_fn)(lh_ptr context, lh_ptr handle);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FS_BACKEND_CLOSE_FN_H */
