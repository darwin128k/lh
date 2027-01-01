/**
 * @file lists.h
 * @brief The lists of a test program; CMake writes the source that defines them.
 */

#ifndef LH_TEST_LISTS_H
#define LH_TEST_LISTS_H

#include <lh/test/list.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief One list for every source of the program, in the order of its CMakeLists.txt. */
extern const lh_test_list_t *const lh_test_lists[];

/** @brief Number of ::lh_test_lists. */
extern const lh_usize_t lh_test_lists_count;

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_LISTS_H */
