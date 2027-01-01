/**
 * @file check.h
 * @brief The checks a test written in C makes.
 *
 * `lh_test_check*` counts a failure and goes on. `lh_test_require*` also leaves the test
 * function, for a condition without which the rest makes no sense; it holds a `return`, so
 * it belongs into the test function itself. Every argument is evaluated once.
 *
 * @code{.c}
 * lh_void
 * date_leap_year(lh_test_t *test)
 * {
 *     lh_test_require(test, lh_date_is_valid(&date));
 *     lh_test_check_eq(test, lh_date_year_days(2024), 366);
 * }
 * @endcode
 */

#ifndef LH_TEST_CHECK_H
#define LH_TEST_CHECK_H

#include <lh/test.h>
#include <lh/test/text.h>
#include <lh/test/value/of.h>

/**
 * @def lh_test_check(test, condition)
 * @brief @p condition is true.
 */
#define lh_test_check(test, condition)                                                             \
    ((lh_void)lh_test_check_at((test), (condition) ? lh_bool_true : lh_bool_false, __FILE__,       \
                               __LINE__, #condition))

/**
 * @def lh_test_check_never(test, text)
 * @brief This line is not reached; @p text, a literal, says what it would mean.
 */
#define lh_test_check_never(test, text)                                                            \
    ((lh_void)lh_test_check_at((test), lh_bool_false, __FILE__, __LINE__, text))

/**
 * @def lh_test_or_return(held)
 * @brief Leave the function, which returns nothing, when the check @p held is false.
 */
#define lh_test_or_return(held)                                                                    \
    do                                                                                             \
    {                                                                                              \
        if (!(held))                                                                               \
        {                                                                                          \
            return;                                                                                \
        }                                                                                          \
    } while (0)

/**
 * @def lh_test_require(test, condition)
 * @brief @p condition is true, or the test ends here.
 */
#define lh_test_require(test, condition)                                                           \
    lh_test_or_return(lh_test_check_at((test), (condition) ? lh_bool_true : lh_bool_false,         \
                                       __FILE__, __LINE__, #condition))

/**
 * @def lh_test_compare(test, relation, left, right, expression)
 * @brief Two integers or two addresses stand in @p relation; the others name theirs.
 */
#define lh_test_compare(test, relation, left, right, expression)                                   \
    lh_test_compare_at((test), (relation), lh_test_value_of(left), lh_test_value_of(right),        \
                       __FILE__, __LINE__, expression)

/**
 * @def lh_test_check_eq(test, left, right)
 * @brief @p left is equal to @p right.
 */
#define lh_test_check_eq(test, left, right)                                                        \
    ((lh_void)lh_test_compare(test, lh_test_relation_eq, left, right, #left " == " #right))

/**
 * @def lh_test_check_ne(test, left, right)
 * @brief @p left is not equal to @p right.
 */
#define lh_test_check_ne(test, left, right)                                                        \
    ((lh_void)lh_test_compare(test, lh_test_relation_ne, left, right, #left " != " #right))

/**
 * @def lh_test_check_lt(test, left, right)
 * @brief @p left is less than @p right.
 */
#define lh_test_check_lt(test, left, right)                                                        \
    ((lh_void)lh_test_compare(test, lh_test_relation_lt, left, right, #left " < " #right))

/**
 * @def lh_test_check_le(test, left, right)
 * @brief @p left is at most @p right.
 */
#define lh_test_check_le(test, left, right)                                                        \
    ((lh_void)lh_test_compare(test, lh_test_relation_le, left, right, #left " <= " #right))

/**
 * @def lh_test_check_gt(test, left, right)
 * @brief @p left is greater than @p right.
 */
#define lh_test_check_gt(test, left, right)                                                        \
    ((lh_void)lh_test_compare(test, lh_test_relation_gt, left, right, #left " > " #right))

/**
 * @def lh_test_check_ge(test, left, right)
 * @brief @p left is at least @p right.
 */
#define lh_test_check_ge(test, left, right)                                                        \
    ((lh_void)lh_test_compare(test, lh_test_relation_ge, left, right, #left " >= " #right))

/**
 * @def lh_test_require_eq(test, left, right)
 * @brief ::lh_test_check_eq, or the test ends here.
 */
#define lh_test_require_eq(test, left, right)                                                      \
    lh_test_or_return(lh_test_compare(test, lh_test_relation_eq, left, right, #left " == " #right))

/**
 * @def lh_test_require_ne(test, left, right)
 * @brief ::lh_test_check_ne, or the test ends here.
 */
#define lh_test_require_ne(test, left, right)                                                      \
    lh_test_or_return(lh_test_compare(test, lh_test_relation_ne, left, right, #left " != " #right))

/**
 * @def lh_test_require_lt(test, left, right)
 * @brief ::lh_test_check_lt, or the test ends here.
 */
#define lh_test_require_lt(test, left, right)                                                      \
    lh_test_or_return(lh_test_compare(test, lh_test_relation_lt, left, right, #left " < " #right))

/**
 * @def lh_test_require_le(test, left, right)
 * @brief ::lh_test_check_le, or the test ends here.
 */
#define lh_test_require_le(test, left, right)                                                      \
    lh_test_or_return(lh_test_compare(test, lh_test_relation_le, left, right, #left " <= " #right))

/**
 * @def lh_test_require_gt(test, left, right)
 * @brief ::lh_test_check_gt, or the test ends here.
 */
#define lh_test_require_gt(test, left, right)                                                      \
    lh_test_or_return(lh_test_compare(test, lh_test_relation_gt, left, right, #left " > " #right))

/**
 * @def lh_test_require_ge(test, left, right)
 * @brief ::lh_test_check_ge, or the test ends here.
 */
#define lh_test_require_ge(test, left, right)                                                      \
    lh_test_or_return(lh_test_compare(test, lh_test_relation_ge, left, right, #left " >= " #right))

/**
 * @def lh_test_check_text_eq(test, left, right)
 * @brief Two NUL-terminated texts have the same characters.
 */
#define lh_test_check_text_eq(test, left, right)                                                   \
    ((lh_void)lh_test_compare_at((test), lh_test_relation_eq, lh_test_value_from_text(left),       \
                                 lh_test_value_from_text(right), __FILE__, __LINE__,               \
                                 #left " == " #right))

/**
 * @def lh_test_check_chars_eq(test, begin, size, text)
 * @brief The @p size characters at @p begin are the NUL-terminated @p text.
 */
#define lh_test_check_chars_eq(test, begin, size, text)                                            \
    ((lh_void)lh_test_compare_at((test), lh_test_relation_eq,                                      \
                                 lh_test_value_from_bytes((begin), (size)),                        \
                                 lh_test_value_from_bytes((text), lh_test_text_get_size(text)),    \
                                 __FILE__, __LINE__, #begin " == " #text))

/**
 * @def lh_test_check_value_eq(test, value, text)
 * @brief The ::lh_test_value_t @p value, made of bytes, is the NUL-terminated @p text.
 */
#define lh_test_check_value_eq(test, value, text)                                                  \
    ((lh_void)lh_test_compare_at((test), lh_test_relation_eq, (value),                             \
                                 lh_test_value_from_bytes((text), lh_test_text_get_size(text)),    \
                                 __FILE__, __LINE__, #value " == " #text))

/**
 * @def lh_test_check_bytes_eq(test, left, right, size)
 * @brief @p size bytes at @p left and at @p right are the same.
 */
#define lh_test_check_bytes_eq(test, left, right, size)                                            \
    ((lh_void)lh_test_compare_at(                                                                  \
        (test), lh_test_relation_eq, lh_test_value_from_bytes((left), (size)),                     \
        lh_test_value_from_bytes((right), (size)), __FILE__, __LINE__, #left " == " #right))

/**
 * @def lh_test_at(test, number)
 * @brief Name the round of a loop: failures that follow show `number = 57`.
 */
#define lh_test_at(test, number) lh_test_enter((test), #number, lh_test_value_of(number))

/**
 * @def lh_test_at_text(test, text)
 * @brief ::lh_test_at for a NUL-terminated text, which lives until the next round.
 */
#define lh_test_at_text(test, text) lh_test_enter((test), #text, lh_test_value_from_text(text))

#endif /* LH_TEST_CHECK_H */
