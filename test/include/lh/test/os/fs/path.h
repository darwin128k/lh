/**
 * @file path.h
 * @brief A path written in a test as text: ::lh_test_os_fs_path_init.
 */

#ifndef LH_TEST_OS_FS_PATH_H
#define LH_TEST_OS_FS_PATH_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/fs/path.h>
#include <lh/core/str/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Make @p self the path @p text, with slashes; end it with ::lh_fs_path_deinit. */
lh_void
lh_test_os_fs_path_init(lh_fs_path_t *self, lh_str_cptr text);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_OS_FS_PATH_H */
