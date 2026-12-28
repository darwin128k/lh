/**
 * @file fn.h
 * @brief Function type ::lh_os_fs_backend_open_fn.
 */

#ifndef LH_OS_FS_BACKEND_OPEN_FN_H
#define LH_OS_FS_BACKEND_OPEN_FN_H

#include <lh/core/char.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/fs/file/mode.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_fs_backend_open_fn
 * @brief Open or create a file at UTF-8 @p path with @p mode.
 *
 * @return Opaque handle on success, or ::lh_null on failure.
 */
typedef lh_ptr(lh_os_fs_backend_open_fn)(lh_ptr context, const lh_char_t *path,
                                         lh_fs_file_mode_t mode);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FS_BACKEND_OPEN_FN_H */
