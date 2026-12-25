/**
 * @file arena.h
 * @brief Fixed-buffer bump allocator: ::lh_memory_arena_t.
 *
 * Manages a caller-owned static or stack buffer with O(1) bump allocation,
 * in-place reallocation when growing the most recent allocation (for
 * `lh_array_t` / `lh_draw_canvas_t` on heap-less MCU targets), and O(1)
 * frame reset. Owns nothing and never touches `malloc`.
 */

#ifndef LH_MEMORY_ARENA_H
#define LH_MEMORY_ARENA_H

#include <lh/core/memory/allocator.h>
#include <lh/core/memory/arena/fields.h>

/** @copybrief lh_memory_arena */
typedef struct lh_memory_arena lh_memory_arena_t;

/**
 * @struct lh_memory_arena
 * @brief Stateful bump allocator over a caller-owned buffer.
 */
struct lh_memory_arena
{
    /** Members: ::lh_memory_arena_fields. */
    lh_memory_arena_fields(lh_byte_t *, lh_usize_t, lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Non-owned backing buffer of @p self. */
lh_byte_t *
lh_memory_arena_get_buffer(const lh_memory_arena_t *self);

/** @brief Store the non-owned backing buffer of @p self. */
lh_void
lh_memory_arena_set_buffer(lh_memory_arena_t *self, lh_byte_t *buffer);

/** @brief Total byte capacity of @p self. */
lh_usize_t
lh_memory_arena_get_capacity(const lh_memory_arena_t *self);

/** @brief Store the byte capacity of @p self. */
lh_void
lh_memory_arena_set_capacity(lh_memory_arena_t *self, lh_usize_t capacity);

/** @brief Current used bytes (bump watermark) in @p self. */
lh_usize_t
lh_memory_arena_get_offset(const lh_memory_arena_t *self);

/** @brief Store the bump watermark of @p self. */
lh_void
lh_memory_arena_set_offset(lh_memory_arena_t *self, lh_usize_t offset);

/** @brief Most recent active tip allocation in @p self, or ::lh_null. */
lh_ptr
lh_memory_arena_get_last_ptr(const lh_memory_arena_t *self);

/** @brief Store the most recent tip allocation pointer of @p self. */
lh_void
lh_memory_arena_set_last_ptr(lh_memory_arena_t *self, lh_ptr last_ptr);

/** @brief Aligned byte size of the most recent tip allocation. */
lh_usize_t
lh_memory_arena_get_last_size(const lh_memory_arena_t *self);

/** @brief Store the aligned byte size of the most recent tip allocation. */
lh_void
lh_memory_arena_set_last_size(lh_memory_arena_t *self, lh_usize_t last_size);

/** @brief Remaining free bytes in @p self (`capacity - offset`). */
lh_usize_t
lh_memory_arena_get_free_size(const lh_memory_arena_t *self);

/**
 * @brief Initialize @p self over caller-owned @p buffer of @p capacity bytes.
 *
 * The buffer must be 8-byte aligned for the arena's rounded allocations to
 * provide 8-byte alignment. The caller retains ownership of the buffer.
 */
lh_void
lh_memory_arena_init(lh_memory_arena_t *self, lh_ptr buffer, lh_usize_t capacity);

/** @brief Reset @p self to empty (`offset = 0`) in O(1). */
lh_void
lh_memory_arena_reset(lh_memory_arena_t *self);

/** @brief Allocate @p size bytes from @p self, or return ::lh_null if full. */
lh_ptr
lh_memory_arena_try_alloc(lh_memory_arena_t *self, lh_usize_t size);

/**
 * @brief Resize @p ptr from @p old_size to @p new_size bytes.
 *
 * When @p ptr is the most recent tip allocation, resizes in place without
 * copying or wasting space. Otherwise allocates a new block and copies
 * `min(old_size, new_size)` bytes.
 */
lh_ptr
lh_memory_arena_try_realloc(lh_memory_arena_t *self, lh_ptr ptr, lh_usize_t old_size,
                            lh_usize_t new_size);

/**
 * @brief Release @p ptr; rewinds the watermark when @p ptr is the most recent
 *        tip allocation, otherwise a no-op.
 */
lh_void
lh_memory_arena_dealloc(lh_memory_arena_t *self, lh_ptr ptr);

/** @brief Bind @p allocator to @p self (sets alloc, dealloc, realloc and context). */
lh_void
lh_memory_arena_init_allocator(lh_memory_arena_t *self, lh_memory_allocator_t *allocator);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MEMORY_ARENA_H */
