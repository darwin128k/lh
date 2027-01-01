/**
 * @file value.h
 * @brief One side of a comparison, as a check sees it: ::lh_test_value_t.
 *
 * A check has to compare two things and, when they differ, show both. This value carries
 * either side through one function instead of one function per type. It borrows what it
 * points to; a value lives no longer than the check it was made for.
 *
 * The comparisons use the operators of C and nothing else of lh, on purpose: lh tests
 * itself with them, and a broken brick must not be able to hide its own failure. Only
 * ::lh_test_value_write, which prints, stands on other bricks.
 */

#ifndef LH_TEST_VALUE_H
#define LH_TEST_VALUE_H

#include <lh/core/io/writer.h>
#include <lh/core/numeric/types.h>
#include <lh/test/value/kind.h>

/**
 * @struct lh_test_value
 * @brief A tagged integer, address or text.
 */
struct lh_test_value
{
    /** Which member of `data` holds the value. */
    lh_test_value_kind_t kind;

    /** The value itself. */
    union
    {
        /** ::lh_test_value_kind_sint. */
        lh_sllong_t sint;
        /** ::lh_test_value_kind_uint. */
        lh_ullong_t uint;
        /** ::lh_test_value_kind_ptr. */
        const lh_void *ptr;
        /** ::lh_test_value_kind_text and ::lh_test_value_kind_other. */
        lh_str_cptr text;

        /** ::lh_test_value_kind_bytes. */
        struct
        {
            const lh_byte_t *begin;
            lh_usize_t size;
        } bytes;
    } data;
};

/** @copybrief lh_test_value */
typedef struct lh_test_value lh_test_value_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief A value holding the signed integer @p number. */
lh_test_value_t
lh_test_value_from_sint(lh_sllong_t number);

/** @brief A value holding the unsigned integer @p number. */
lh_test_value_t
lh_test_value_from_uint(lh_ullong_t number);

/** @brief A value holding the address @p ptr, which may be ::lh_null and is not read. */
lh_test_value_t
lh_test_value_from_ptr(const lh_void *ptr);

/** @brief A value holding the NUL-terminated @p text, or ::lh_null. It is not copied. */
lh_test_value_t
lh_test_value_from_text(lh_str_cptr text);

/**
 * @brief A value holding @p size bytes at @p begin. They are not copied.
 *
 * @param begin May be ::lh_null when @p size is 0.
 * @param size  Number of bytes.
 */
lh_test_value_t
lh_test_value_from_bytes(const lh_void *begin, lh_usize_t size);

/**
 * @brief A value of a type that is none of the others, as the @p text a reader should see.
 *
 * The caller has compared it already: it is equal to nothing, itself included.
 */
lh_test_value_t
lh_test_value_from_other(lh_str_cptr text);

/** @brief What @p self holds. */
lh_test_value_kind_t
lh_test_value_get_kind(const lh_test_value_t *self);

/**
 * @brief Whether both hold the same value.
 *
 * Integers are compared as numbers, whatever their signs: -1 is not the largest unsigned
 * number. Texts are equal when all characters are, and ::lh_null equals only ::lh_null.
 *
 * @return ::lh_bool_false also for an integer, an address and a text among each other.
 */
lh_bool_t
lh_test_value_is_equal(const lh_test_value_t *self, const lh_test_value_t *other);

/**
 * @brief Whether @p self comes before @p other.
 *
 * Integers are compared as numbers, addresses by their position, texts by the first byte
 * that differs, with ::lh_null before every text, and bytes like texts.
 *
 * @return ::lh_bool_false also for an integer, an address and a text among each other;
 *         ::lh_test_value_is_comparable tells that case apart.
 */
lh_bool_t
lh_test_value_is_less(const lh_test_value_t *self, const lh_test_value_t *other);

/** @brief Whether both are integers, both addresses, both texts, or both bytes. */
lh_bool_t
lh_test_value_is_comparable(const lh_test_value_t *self, const lh_test_value_t *other);

/**
 * @brief Write @p self for a reader: a decimal number, a `0x` address, a quoted text or
 *        quoted bytes with `\\x` before those that are no ASCII text, or the text of another value
 * as it is.
 *
 * @return ::lh_bool_false when @p writer refuses it.
 */
lh_bool_t
lh_test_value_write(const lh_test_value_t *self, lh_io_writer_t *writer);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_VALUE_H */
