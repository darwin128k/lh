/**
 * @file initializer.h
 * @brief Compile-time initializers for ::lh_test_list_t.
 */

#ifndef LH_TEST_LIST_INITIALIZER_H
#define LH_TEST_LIST_INITIALIZER_H

#include <lh/core/initializer.h>

/**
 * @def lh_test_list_initializer_by_count(entries, count)
 * @brief Produces a brace-enclosed initializer for ::lh_test_list_t.
 */
#define lh_test_list_initializer_by_count(entries, count) lh_initializer(entries, count)

/**
 * @def lh_test_list_initializer(entries)
 * @brief ::lh_test_list_initializer_by_count for a whole array.
 */
#define lh_test_list_initializer(entries)                                                          \
    lh_test_list_initializer_by_count(entries, sizeof(entries) / sizeof((entries)[0]))

#endif /* LH_TEST_LIST_INITIALIZER_H */
