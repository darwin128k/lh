/**
 * @file fn.h
 * @brief Function type ::lh_os_fs_backend_remove_fn.
 */

#ifndef LH_OS_FS_BACKEND_REMOVE_FN_H
#define LH_OS_FS_BACKEND_REMOVE_FN_H

#include <lh/core/bool.h>
#include <lh/core/char.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_fs_backend_remove_fn
 * @brief Delete the file at UTF-8 @p path.
 */
typedef lh_bool_t(lh_os_fs_backend_remove_fn)(lh_ptr context, const lh_char_t *path);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FS_BACKEND_REMOVE_FN_H */
