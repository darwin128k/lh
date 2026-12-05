/**
 * @file fields.h
 * @brief Macro for declaring the intrusive free-list link members of ::lh_memory_heap_node_t.
 */

#ifndef LH_MEMORY_HEAP_NODE_FIELDS_H
#define LH_MEMORY_HEAP_NODE_FIELDS_H

/**
 * @def lh_memory_heap_node_fields(block_ptr_type)
 * @brief Expands to the doubly-linked free-list pointers stored inside a free
 *        block's payload region (`prev` and `next`).
 *
 * @param block_ptr_type Pointer type to ::lh_memory_heap_block_t.
 */
#define lh_memory_heap_node_fields(block_ptr_type)                                                 \
    block_ptr_type prev;                                                                           \
    block_ptr_type next

#endif /* LH_MEMORY_HEAP_NODE_FIELDS_H */
