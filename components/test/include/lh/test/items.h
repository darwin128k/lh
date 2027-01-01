/**
 * @file items.h
 * @brief A check of numbers in a row: ::lh_test_check_items_eq.
 */

#ifndef LH_TEST_ITEMS_H
#define LH_TEST_ITEMS_H

#include <lh/test/check.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Check that two rows of items are the same bytes and equally long.
 *
 * The failure names the first item that differs.
 *
 * @param test           The running test.
 * @param left           The row under test; not read when @p left_count is 0.
 * @param left_count     Number of its items.
 * @param right          The row it should be.
 * @param right_count    Number of its items.
 * @param item_size      Size of one item. The items hold no padding.
 * @param file           File of the check.
 * @param line           Line of the check.
 * @param expression     Text of the check.
 * @return Whether the rows are the same, so that a caller can stop.
 */
lh_bool_t
lh_test_items_check_at(lh_test_t *test, const lh_void *left, lh_usize_t left_count,
                       const lh_void *right, lh_usize_t right_count, lh_usize_t item_size,
                       lh_str_cptr file, lh_uint_t line, lh_str_cptr expression);

LH_COMPILER_EXTERN_C_END

/**
 * @def lh_test_check_items_eq(test, begin, count, type, ...)
 * @brief The @p count items at @p begin are the listed ones, each a @p type.
 */
#define lh_test_check_items_eq(test, begin, count, type, ...)                                      \
    ((lh_void)lh_test_items_check_at((test), (begin), (count), (const type[]){__VA_ARGS__},        \
                                     sizeof((const type[]){__VA_ARGS__}) / sizeof(type),           \
                                     sizeof(type), __FILE__, __LINE__,                             \
                                     #begin " == {" #__VA_ARGS__ "}"))

#endif /* LH_TEST_ITEMS_H */
