/**
 * @file initializer.h
 * @brief Macro for initializing a ::lh_test_entry_t value.
 */

#ifndef LH_TEST_ENTRY_INITIALIZER_H
#define LH_TEST_ENTRY_INITIALIZER_H

#include <lh/core/initializer.h>

/**
 * @def lh_test_entry_initializer(suite, name, fn)
 * @brief Produces a brace-enclosed initializer for ::lh_test_entry_t.
 *
 * @code{.c}
 * static const lh_test_entry_t tests[] = {
 *     lh_test_entry_initializer("date", "a_leap_year_has_366_days", date_leap_year),
 * };
 * @endcode
 *
 * @param suite Suite, a text.
 * @param name  Name inside the suite, a text.
 * @param fn    The test function (::lh_test_fn).
 */
#define lh_test_entry_initializer(suite, name, fn) lh_initializer(suite, name, fn)

/**
 * @def lh_test_entry_of(suite, name)
 * @brief The entry of the function `suite_name`: the name of a test written once.
 *
 * @param suite Suite, a word.
 * @param name  Name inside the suite, a word.
 */
#define lh_test_entry_of(suite, name) lh_test_entry_initializer(#suite, #name, suite##_##name)

#endif /* LH_TEST_ENTRY_INITIALIZER_H */
