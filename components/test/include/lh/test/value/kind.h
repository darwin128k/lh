/**
 * @file kind.h
 * @brief What a ::lh_test_value_t holds.
 */

#ifndef LH_TEST_VALUE_KIND_H
#define LH_TEST_VALUE_KIND_H

/**
 * @enum lh_test_value_kind
 * @brief The four families a check compares and prints.
 */
enum lh_test_value_kind
{
    /** A signed integer of any width. */
    lh_test_value_kind_sint,
    /** An unsigned integer of any width, ::lh_bool_t included. */
    lh_test_value_kind_uint,
    /** An address. */
    lh_test_value_kind_ptr,
    /** A NUL-terminated text, compared by its characters; may be ::lh_null. */
    lh_test_value_kind_text
};

/** @copybrief lh_test_value_kind */
typedef enum lh_test_value_kind lh_test_value_kind_t;

#endif /* LH_TEST_VALUE_KIND_H */
