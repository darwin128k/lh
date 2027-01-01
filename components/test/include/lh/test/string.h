/**
 * @file string.h
 * @brief A text with its own room: ::lh_test_string_t.
 *
 * For helpers that build what a check expects, or gather what the code under test gave.
 * It has no heap behind it and owns nothing elsewhere, so it is passed and returned by
 * value like a number. What does not fit marks the string as cut, and no check on a cut
 * string holds.
 */

#ifndef LH_TEST_STRING_H
#define LH_TEST_STRING_H

#include <lh/core/str/view.h>
#include <lh/test/check.h>

/**
 * @def LH_TEST_STRING_CAPACITY
 * @brief Size of the room, the terminating NUL included.
 */
#ifndef LH_TEST_STRING_CAPACITY
#    define LH_TEST_STRING_CAPACITY 1024
#endif

/**
 * @struct lh_test_string
 * @brief The text; `{0}` is the empty one.
 */
struct lh_test_string
{
    /** Number of bytes; a NUL may be among them. */
    lh_usize_t size;
    /** Whether something did not fit. */
    lh_bool_t cut;
    /** The bytes and a NUL after them. */
    lh_char_t data[LH_TEST_STRING_CAPACITY];
};

/** @copybrief lh_test_string */
typedef struct lh_test_string lh_test_string_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief A copy of the NUL-terminated @p text; ::lh_null gives the empty string. */
lh_test_string_t
lh_test_string_from(lh_str_cptr text);

/** @brief A copy of the @p size bytes at @p begin. */
lh_test_string_t
lh_test_string_from_bytes(const lh_void *begin, lh_usize_t size);

/** @brief A copy of what @p view shows. */
lh_test_string_t
lh_test_string_from_view(lh_str_view_t view);

/** @brief @p count times @p value. */
lh_test_string_t
lh_test_string_from_char(lh_char_t value, lh_usize_t count);

/** @brief Forget the text. */
lh_void
lh_test_string_clear(lh_test_string_t *self);

/** @brief Add the NUL-terminated @p text. */
lh_void
lh_test_string_append(lh_test_string_t *self, lh_str_cptr text);

/** @brief Add the @p size bytes at @p begin. */
lh_void
lh_test_string_append_bytes(lh_test_string_t *self, const lh_void *begin, lh_usize_t size);

/** @brief Add the text of @p other. */
lh_void
lh_test_string_append_string(lh_test_string_t *self, lh_test_string_t other);

/** @brief Add one byte. */
lh_void
lh_test_string_append_char(lh_test_string_t *self, lh_char_t value);

/** @brief Add @p number in decimal. */
lh_void
lh_test_string_append_number(lh_test_string_t *self, lh_sllong_t number);

/** @brief Whether the two are the same bytes and neither was cut. */
lh_bool_t
lh_test_string_is_equal(const lh_test_string_t *self, const lh_test_string_t *other);

/**
 * @brief Check that the two are the same bytes.
 *
 * @return Whether they were, so that a caller can stop.
 */
lh_bool_t
lh_test_string_check_at(lh_test_t *test, lh_test_string_t left, lh_test_string_t right,
                        lh_str_cptr file, lh_uint_t line, lh_str_cptr expression);

LH_COMPILER_EXTERN_C_END

/**
 * @def lh_test_check_string_eq(test, string, text)
 * @brief The ::lh_test_string_t @p string is the NUL-terminated @p text.
 */
#define lh_test_check_string_eq(test, string, text)                                                \
    ((lh_void)lh_test_string_check_at((test), (string), lh_test_string_from(text), __FILE__,       \
                                      __LINE__, #string " == " #text))

/**
 * @def lh_test_check_strings_eq(test, left, right)
 * @brief Two ::lh_test_string_t are the same bytes.
 */
#define lh_test_check_strings_eq(test, left, right)                                                \
    ((lh_void)lh_test_string_check_at((test), (left), (right), __FILE__, __LINE__,                 \
                                      #left " == " #right))

#endif /* LH_TEST_STRING_H */
