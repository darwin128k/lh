/**
 * @file entry.h
 * @brief One line in the list of tests: ::lh_test_entry_t.
 *
 * C has no way to register a function by defining it, so the tests of a program are an
 * array of these, written down where the functions are. The full name of a test is
 * `suite.name`.
 */

#ifndef LH_TEST_ENTRY_H
#define LH_TEST_ENTRY_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>
#include <lh/core/str/ptr.h>
#include <lh/test/fn.h>

/**
 * @struct lh_test_entry
 * @brief A test function under its name.
 */
struct lh_test_entry
{
    /** What the test is about; shared by several tests. */
    lh_str_cptr suite;
    /** What the test says. */
    lh_str_cptr name;
    /** The test. */
    lh_test_fn *fn;
};

/** @copybrief lh_test_entry */
typedef struct lh_test_entry lh_test_entry_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Suite of @p self. */
lh_str_cptr
lh_test_entry_get_suite(const lh_test_entry_t *self);

/** @brief Name of @p self inside its suite. */
lh_str_cptr
lh_test_entry_get_name(const lh_test_entry_t *self);

/** @brief Function of @p self. */
lh_test_fn *
lh_test_entry_get_fn(const lh_test_entry_t *self);

/**
 * @brief Character @p index of the full name `suite.name`, NUL at its end.
 *
 * @param self  The entry.
 * @param index At most the length of the full name.
 */
lh_char_t
lh_test_entry_get_char(const lh_test_entry_t *self, lh_usize_t index);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_ENTRY_H */
