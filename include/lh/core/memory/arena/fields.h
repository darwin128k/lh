/**
 * @file fields.h
 * @brief Member fields of ::lh_memory_arena_t.
 */

#ifndef LH_MEMORY_ARENA_FIELDS_H
#define LH_MEMORY_ARENA_FIELDS_H

/**
 * @def lh_memory_arena_fields
 * @brief Non-owning bump allocator state over a caller-supplied byte buffer:
 *
 * - `buffer`    — caller-owned backing bytes;
 * - `capacity`  — total size of `buffer` in bytes;
 * - `offset`    — current bump watermark (`0 .. capacity`);
 * - `last_ptr`  — most recent active allocation (for in-place tip growth);
 * - `last_size` — aligned byte size of `last_ptr`.
 */
#define lh_memory_arena_fields(byte_ptr_type, size_type, ptr_type)                                 \
    byte_ptr_type buffer;                                                                          \
    size_type capacity;                                                                            \
    size_type offset;                                                                              \
    ptr_type last_ptr;                                                                             \
    size_type last_size

#endif /* LH_MEMORY_ARENA_FIELDS_H */
