/**
 * @file dir.h
 * @brief Removal of a directory a test has made: ::lh_test_os_fs_dir_remove.
 *
 * lh_os makes directories and removes none, so the tests need this of their own.
 */

#ifndef LH_TEST_OS_FS_DIR_H
#define LH_TEST_OS_FS_DIR_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/str/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Remove the empty directory at @p path, which is in ASCII. */
lh_bool_t
lh_test_os_fs_dir_remove(lh_str_cptr path);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_OS_FS_DIR_H */
