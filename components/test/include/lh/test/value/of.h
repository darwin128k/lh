/**
 * @file of.h
 * @brief Make a ::lh_test_value_t from an expression, by its type. C only.
 */

#ifndef LH_TEST_VALUE_OF_H
#define LH_TEST_VALUE_OF_H

#include <lh/test/value.h>

/**
 * @def lh_test_value_of(expression)
 * @brief The value of @p expression, which is evaluated once.
 *
 * Every integer type becomes a signed or an unsigned number, everything else has to be a
 * pointer and becomes an address. That includes `char *`: a text is compared by its
 * characters only through ::lh_test_value_from_text. A `float`, a `double` or a
 * structure does not compile.
 *
 * The type is the one that arithmetic gives: a compiler may keep an enumeration apart from
 * every integer type until then.
 */
#define lh_test_value_of(expression)                                                               \
    _Generic(1 ? (expression) : (expression),                                                      \
        _Bool: lh_test_value_from_uint,                                                            \
        unsigned char: lh_test_value_from_uint,                                                    \
        unsigned short: lh_test_value_from_uint,                                                   \
        unsigned int: lh_test_value_from_uint,                                                     \
        unsigned long: lh_test_value_from_uint,                                                    \
        unsigned long long: lh_test_value_from_uint,                                               \
        char: lh_test_value_from_sint,                                                             \
        signed char: lh_test_value_from_sint,                                                      \
        short: lh_test_value_from_sint,                                                            \
        int: lh_test_value_from_sint,                                                              \
        long: lh_test_value_from_sint,                                                             \
        long long: lh_test_value_from_sint,                                                        \
        default: lh_test_value_from_ptr)(expression)

#endif /* LH_TEST_VALUE_OF_H */
