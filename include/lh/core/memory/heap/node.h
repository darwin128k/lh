/**
 * @file node.h
 * @brief Intrusive doubly-linked free-list node stored inside a free ::lh_memory_heap_block_t.
 *
 * While a heap block is free, its user payload region is unused by callers and
 * stores two block pointers (`prev` and `next`) linking it into one of the
 * heap's segregated free buckets. When the block is allocated, those bytes are
 * handed over as user payload.
 */

#ifndef LH_MEMORY_HEAP_NODE_H
#define LH_MEMORY_HEAP_NODE_H

#include <lh/core/memory/heap/block.h>
#include <lh/core/memory/heap/node/fields.h>

/**
 * @struct lh_memory_heap_node
 * @brief Intrusive free-list links embedded in the payload of a free block.
 *
 * Public typedef: ::lh_memory_heap_node_t.
 */
struct lh_memory_heap_node
{
    /** Members: ::lh_memory_heap_node_fields. */
    lh_memory_heap_node_fields(lh_memory_heap_block_t *);
};
/** @copybrief lh_memory_heap_node */
typedef struct lh_memory_heap_node lh_memory_heap_node_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the previous block link in the same free bucket.
 * @param self Free-list node to read (not ::lh_null).
 * @return Previous free block pointer, or ::lh_null if @p self is the bucket head.
 */
lh_memory_heap_block_t *
lh_memory_heap_node_get_prev(const lh_memory_heap_node_t *self);

/**
 * @brief Write the previous block link in the same free bucket.
 * @param self Free-list node to modify (not ::lh_null).
 * @param prev New previous free block pointer (or ::lh_null).
 */
lh_void
lh_memory_heap_node_set_prev(lh_memory_heap_node_t *self, lh_memory_heap_block_t *prev);

/**
 * @brief Read the next block link in the same free bucket.
 * @param self Free-list node to read (not ::lh_null).
 * @return Next free block pointer, or ::lh_null if @p self is the bucket tail.
 */
lh_memory_heap_block_t *
lh_memory_heap_node_get_next(const lh_memory_heap_node_t *self);

/**
 * @brief Write the next block link in the same free bucket.
 * @param self Free-list node to modify (not ::lh_null).
 * @param next New next free block pointer (or ::lh_null).
 */
lh_void
lh_memory_heap_node_set_next(lh_memory_heap_node_t *self, lh_memory_heap_block_t *next);

/**
 * @brief Obtain the free-list node view residing in @p block's payload.
 * @param block Free block header (not ::lh_null).
 * @return Pointer to the ::lh_memory_heap_node_t inside @p block.
 */
lh_memory_heap_node_t *
lh_memory_heap_node_from_block(lh_memory_heap_block_t *block);

/**
 * @brief Clear both links of @p self to ::lh_null.
 * @param self Free-list node to reset (not ::lh_null).
 */
lh_void
lh_memory_heap_node_init(lh_memory_heap_node_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MEMORY_HEAP_NODE_H */
