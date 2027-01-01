/**
 * @file file.h
 * @brief A file a test needs on the disk: `lh_test_os_fs_file_*`.
 *
 * Paths are UTF-8 on every system, as lh_os takes them.
 */

#ifndef LH_TEST_OS_FS_FILE_H
#define LH_TEST_OS_FS_FILE_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/str/ptr.h>
#include <lh/test/string.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Make the file at @p path hold @p text and nothing else. */
lh_bool_t
lh_test_os_fs_file_write(lh_str_cptr path, lh_str_cptr text);

/** @brief What the file at @p path holds; the empty string when there is none. */
lh_test_string_t
lh_test_os_fs_file_read(lh_str_cptr path);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_OS_FS_FILE_H */
