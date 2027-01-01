/**
 * @file block.h
 * @brief Bytes with their own room: ::lh_test_block_t.
 *
 * What ::lh_test_string_t is for a text, for a file or a frame put together in a test:
 * no heap, passed and returned by value. What does not fit marks the block as cut, and no
 * check on a cut block holds.
 */

#ifndef LH_TEST_BLOCK_H
#define LH_TEST_BLOCK_H

#include <lh/core/memory/view.h>
#include <lh/test/check.h>

/**
 * @def LH_TEST_BLOCK_CAPACITY
 * @brief Size of the room.
 */
#ifndef LH_TEST_BLOCK_CAPACITY
#    define LH_TEST_BLOCK_CAPACITY 4096
#endif

/**
 * @struct lh_test_block
 * @brief The bytes; `{0}` is the empty block.
 */
struct lh_test_block
{
    /** Number of bytes. */
    lh_usize_t size;
    /** Whether something did not fit. */
    lh_bool_t cut;
    /** The bytes. */
    lh_byte_t data[LH_TEST_BLOCK_CAPACITY];
};

/** @copybrief lh_test_block */
typedef struct lh_test_block lh_test_block_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief A copy of the @p size bytes at @p begin. */
lh_test_block_t
lh_test_block_from(const lh_void *begin, lh_usize_t size);

/** @brief @p count times @p value. */
lh_test_block_t
lh_test_block_from_byte(lh_byte_t value, lh_usize_t count);

/** @brief The bytes as a view, for as long as @p self stays and does not change. */
lh_memory_view_t
lh_test_block_get_view(const lh_test_block_t *self);

/** @brief Forget the bytes. */
lh_void
lh_test_block_clear(lh_test_block_t *self);

/** @brief Cut off the end, or add zeros, until @p self has @p size bytes. */
lh_void
lh_test_block_resize(lh_test_block_t *self, lh_usize_t size);

/** @brief Add the @p size bytes at @p begin. */
lh_void
lh_test_block_append(lh_test_block_t *self, const lh_void *begin, lh_usize_t size);

/** @brief Add one byte. */
lh_void
lh_test_block_append_byte(lh_test_block_t *self, lh_byte_t value);

/**
 * @brief Check that the two are the same bytes.
 *
 * @return Whether they were, so that a caller can stop.
 */
lh_bool_t
lh_test_block_check_at(lh_test_t *test, lh_test_block_t left, lh_test_block_t right,
                       lh_str_cptr file, lh_uint_t line, lh_str_cptr expression);

LH_COMPILER_EXTERN_C_END

/**
 * @def lh_test_block_of(...)
 * @brief A block of the listed bytes.
 */
#define lh_test_block_of(...)                                                                      \
    lh_test_block_from((const lh_byte_t[]){__VA_ARGS__}, sizeof((const lh_byte_t[]){__VA_ARGS__}))

/**
 * @def lh_test_check_block_eq(test, left, right)
 * @brief Two ::lh_test_block_t are the same bytes.
 */
#define lh_test_check_block_eq(test, left, right)                                                  \
    ((lh_void)lh_test_block_check_at((test), (left), (right), __FILE__, __LINE__,                  \
                                     #left " == " #right))

#endif /* LH_TEST_BLOCK_H */
