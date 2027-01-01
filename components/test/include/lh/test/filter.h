/**
 * @file filter.h
 * @brief Choose tests by their full name.
 */

#ifndef LH_TEST_FILTER_H
#define LH_TEST_FILTER_H

#include <lh/core/bool.h>
#include <lh/test/entry.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Whether @p pattern names @p entry.
 *
 * The pattern has to fit the whole `suite.name`. `*` stands for any characters, also none;
 * everything else stands for itself: `date.*`, `*.leap*`, `date.a_leap_year_has_366_days`.
 *
 * @param pattern NUL-terminated pattern; ::lh_null chooses every test.
 * @param entry   The test.
 */
lh_bool_t
lh_test_filter_matches(lh_str_cptr pattern, const lh_test_entry_t *entry);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_FILTER_H */
