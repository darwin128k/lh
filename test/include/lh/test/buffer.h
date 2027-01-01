/**
 * @file buffer.h
 * @brief Bytes on the heap: ::lh_test_buffer_t.
 *
 * For data that is large, or whose ends matter: the block is exactly as large as asked,
 * so that a sanitizer sees the first step outside it. Small data that is only put together
 * and compared has ::lh_test_block_t, which needs no end.
 */

#ifndef LH_TEST_BUFFER_H
#define LH_TEST_BUFFER_H

#include <lh/core/bool.h>
#include <lh/core/byte.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>
#include <lh/core/void.h>

/**
 * @struct lh_test_buffer
 * @brief A block of its own; `{0}` is the empty one. The program ends when the heap has none.
 */
struct lh_test_buffer
{
    /** The bytes; ::lh_null at first and after the end. */
    lh_byte_t *data;
    /** Number of bytes. */
    lh_usize_t size;
};

/** @copybrief lh_test_buffer */
typedef struct lh_test_buffer lh_test_buffer_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief @p size bytes of @p value. */
lh_void
lh_test_buffer_init(lh_test_buffer_t *self, lh_usize_t size, lh_byte_t value);

/** @brief A copy of the @p size bytes at @p begin. */
lh_void
lh_test_buffer_init_from(lh_test_buffer_t *self, const lh_void *begin, lh_usize_t size);

/** @brief Give the block back; the buffer is empty afterwards. */
lh_void
lh_test_buffer_deinit(lh_test_buffer_t *self);

/** @brief Cut off the end, or add zeros, until there are @p size bytes; the block moves. */
lh_void
lh_test_buffer_resize(lh_test_buffer_t *self, lh_usize_t size);

/** @brief Add the @p size bytes at @p begin, which lie elsewhere; the block moves. */
lh_void
lh_test_buffer_append(lh_test_buffer_t *self, const lh_void *begin, lh_usize_t size);

/** @brief Add the characters of @p text, without its zero; the block moves. */
lh_void
lh_test_buffer_append_text(lh_test_buffer_t *self, const char *text);

/** @brief Add one byte; the block moves. */
lh_void
lh_test_buffer_append_byte(lh_test_buffer_t *self, lh_byte_t value);

/** @brief Whether the two hold the same bytes. */
lh_bool_t
lh_test_buffer_is_equal(const lh_test_buffer_t *self, const lh_test_buffer_t *other);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_BUFFER_H */
