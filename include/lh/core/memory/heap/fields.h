/**
 * @file fields.h
 * @brief Macro and bucket dimensions for ::lh_memory_heap_t.
 */

#ifndef LH_MEMORY_HEAP_FIELDS_H
#define LH_MEMORY_HEAP_FIELDS_H

/**
 * @def LH_MEMORY_HEAP_FL_COUNT
 * @brief Number of power-of-two first-level size classes (16 classes).
 */
#define LH_MEMORY_HEAP_FL_COUNT 16U

/**
 * @def LH_MEMORY_HEAP_SL_LOG2
 * @brief Base-2 logarithm of the sub-bucket count per first-level class.
 */
#define LH_MEMORY_HEAP_SL_LOG2 2U

/**
 * @def LH_MEMORY_HEAP_SL_COUNT
 * @brief Number of linear sub-buckets within each first-level class (`4`).
 */
#define LH_MEMORY_HEAP_SL_COUNT (1U << LH_MEMORY_HEAP_SL_LOG2)

/**
 * @def LH_MEMORY_HEAP_BUCKET_COUNT
 * @brief Total segregated free-list heads stored in ::lh_memory_heap_t (`64`).
 */
#define LH_MEMORY_HEAP_BUCKET_COUNT (LH_MEMORY_HEAP_FL_COUNT * LH_MEMORY_HEAP_SL_COUNT)

/**
 * @def lh_memory_heap_fields(ptr_type, usize_type, u32_type, u8_type, block_ptr_type)
 * @brief Expands to the state and segregated free-list members of ::lh_memory_heap_t.
 *
 * @param ptr_type       Untyped pointer type (::lh_ptr).
 * @param usize_type     Unsigned byte-size type (::lh_usize_t).
 * @param u32_type       32-bit bitmask type for first-level occupancy (::lh_u32_t).
 * @param u8_type        8-bit bitmask type for second-level occupancy (::lh_u8_t).
 * @param block_ptr_type Pointer type to ::lh_memory_heap_block_t.
 */
#define lh_memory_heap_fields(ptr_type, usize_type, u32_type, u8_type, block_ptr_type)             \
    ptr_type begin;                                                                                \
    ptr_type end;                                                                                  \
    usize_type total_size;                                                                         \
    usize_type free_size;                                                                          \
    u32_type fl_bitmap;                                                                            \
    u8_type sl_bitmap[LH_MEMORY_HEAP_FL_COUNT];                                                    \
    block_ptr_type buckets[LH_MEMORY_HEAP_BUCKET_COUNT]

#endif /* LH_MEMORY_HEAP_FIELDS_H */
