/**
 * @file fields.h
 * @brief Macro for declaring the header members of ::lh_memory_heap_block_t.
 */

#ifndef LH_MEMORY_HEAP_BLOCK_FIELDS_H
#define LH_MEMORY_HEAP_BLOCK_FIELDS_H

/**
 * @def lh_memory_heap_block_fields(size_type)
 * @brief Expands to the boundary-tag members of a heap block header:
 *        the physically previous block size (`prev_size`) and the packed
 *        current block size plus status flags (`meta`).
 *
 * @param size_type Unsigned size integer type (::lh_usize_t).
 */
#define lh_memory_heap_block_fields(size_type)                                                     \
    size_type prev_size;                                                                           \
    size_type meta

#endif /* LH_MEMORY_HEAP_BLOCK_FIELDS_H */
