/**
 * @file failure.h
 * @brief One check that did not hold: ::lh_test_failure_t.
 */

#ifndef LH_TEST_FAILURE_H
#define LH_TEST_FAILURE_H

#include <lh/test/place.h>

/**
 * @struct lh_test_failure
 * @brief Where the check is, what it said, and the values it saw.
 *
 * Everything is borrowed and lives only during the call of the report.
 */
struct lh_test_failure
{
    /** Source file, as the compiler names it. */
    lh_str_cptr file;
    /** Line in @ref file. */
    lh_uint_t line;
    /** The check as it is written, or a message. */
    lh_str_cptr expression;
    /** The left value, or ::lh_null when nothing was compared. */
    const lh_test_value_t *left;
    /** The right value, or ::lh_null when nothing was compared. */
    const lh_test_value_t *right;
    /** What the test adds for the reader, or ::lh_null. */
    lh_str_cptr note;
    /** Where in the test it happened, the outermost place first; may be ::lh_null. */
    const lh_test_place_t *places;
    /** Number of @ref places. */
    lh_usize_t places_count;
};

/** @copybrief lh_test_failure */
typedef struct lh_test_failure lh_test_failure_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Fill @p self, without a note and without places.
 *
 * @p left and @p right are both set or both ::lh_null.
 */
lh_void
lh_test_failure_init(lh_test_failure_t *self, lh_str_cptr file, lh_uint_t line,
                     lh_str_cptr expression, const lh_test_value_t *left,
                     const lh_test_value_t *right);

/** @brief Write only the note, a text for the reader, or ::lh_null. */
lh_void
lh_test_failure_set_note(lh_test_failure_t *self, lh_str_cptr note);

/** @brief Write only the places, @p count of them, the outermost first. */
lh_void
lh_test_failure_set_places(lh_test_failure_t *self, const lh_test_place_t *places,
                           lh_usize_t count);

/** @brief Number of places. */
lh_usize_t
lh_test_failure_get_places_count(const lh_test_failure_t *self);

/** @brief Place @p index, which is less than their number. */
const lh_test_place_t *
lh_test_failure_get_place(const lh_test_failure_t *self, lh_usize_t index);

/** @brief Source file of the check. */
lh_str_cptr
lh_test_failure_get_file(const lh_test_failure_t *self);

/** @brief Line of the check. */
lh_uint_t
lh_test_failure_get_line(const lh_test_failure_t *self);

/** @brief The check as it is written. */
lh_str_cptr
lh_test_failure_get_expression(const lh_test_failure_t *self);

/** @brief The left value, or ::lh_null. */
const lh_test_value_t *
lh_test_failure_get_left(const lh_test_failure_t *self);

/** @brief The right value, or ::lh_null. */
const lh_test_value_t *
lh_test_failure_get_right(const lh_test_failure_t *self);

/** @brief The note, or ::lh_null. */
lh_str_cptr
lh_test_failure_get_note(const lh_test_failure_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_FAILURE_H */
