/**
 * @file block.h
 * @brief Boundary-tag block header (::lh_memory_heap_block_t) used by ::lh_memory_heap_t.
 *
 * Every block in a static heap begins with an aligned ::lh_memory_heap_block_t
 * header followed immediately by user payload bytes (or, while free, an
 * intrusive ::lh_memory_heap_node_t doubly-linked list node at the payload start).
 *
 * Block sizes and addresses are always multiples of ::LH_MEMORY_HEAP_BLOCK_ALIGN
 * (`2 * sizeof(lh_usize_t)`: 8 bytes on 32-bit targets, 16 bytes on 64-bit targets),
 * leaving the low address/size bits available for flags in @c meta.
 */

#ifndef LH_MEMORY_HEAP_BLOCK_H
#define LH_MEMORY_HEAP_BLOCK_H

#include <lh/core/bool.h>
#include <lh/core/cast/static.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/memory/heap/block/fields.h>
#include <lh/core/ptr.h>
#include <lh/core/size.h>

/**
 * @struct lh_memory_heap_block
 * @brief Boundary-tag header preceding every heap block's payload.
 *
 * Stores the byte size of the physically preceding block (`prev_size`, 0 on
 * the first block) and packed size/flag metadata (`meta`) for this block.
 * Public typedef: ::lh_memory_heap_block_t.
 */
struct lh_memory_heap_block
{
    /** Members: ::lh_memory_heap_block_fields. */
    lh_memory_heap_block_fields(lh_usize_t);
};
/** @copybrief lh_memory_heap_block */
typedef struct lh_memory_heap_block lh_memory_heap_block_t;

/**
 * @def LH_MEMORY_HEAP_BLOCK_HEADER_SIZE
 * @brief Byte size of ::lh_memory_heap_block_t (`2 * sizeof(lh_usize_t)`).
 */
#define LH_MEMORY_HEAP_BLOCK_HEADER_SIZE lh_cast_static(lh_usize_t, sizeof(lh_memory_heap_block_t))

/**
 * @def LH_MEMORY_HEAP_BLOCK_ALIGN
 * @brief Byte alignment shared by all heap block headers and user payloads.
 */
#define LH_MEMORY_HEAP_BLOCK_ALIGN LH_MEMORY_HEAP_BLOCK_HEADER_SIZE

/**
 * @def LH_MEMORY_HEAP_BLOCK_MIN_PAYLOAD_SIZE
 * @brief Minimum payload space required to hold free-list links (`2 * sizeof(lh_ptr)`).
 */
#define LH_MEMORY_HEAP_BLOCK_MIN_PAYLOAD_SIZE lh_cast_static(lh_usize_t, 2U * sizeof(lh_ptr))

/**
 * @def LH_MEMORY_HEAP_BLOCK_MIN_SIZE
 * @brief Smallest total byte size (header + payload) of any real heap block.
 */
#define LH_MEMORY_HEAP_BLOCK_MIN_SIZE                                                              \
    lh_cast_static(lh_usize_t,                                                                     \
                   LH_MEMORY_HEAP_BLOCK_HEADER_SIZE + LH_MEMORY_HEAP_BLOCK_MIN_PAYLOAD_SIZE)

/**
 * @def LH_MEMORY_HEAP_BLOCK_FLAG_FREE
 * @brief Bit flag in @c meta set when a block is free and linked in a bucket.
 */
#define LH_MEMORY_HEAP_BLOCK_FLAG_FREE lh_cast_static(lh_usize_t, 1U)

/**
 * @def LH_MEMORY_HEAP_BLOCK_FLAG_SENTINEL
 * @brief Bit flag in @c meta marking the zero-size end sentinel block.
 */
#define LH_MEMORY_HEAP_BLOCK_FLAG_SENTINEL lh_cast_static(lh_usize_t, 2U)

/**
 * @def LH_MEMORY_HEAP_BLOCK_FLAG_MASK
 * @brief Bitmask covering all low flag bits inside @c meta.
 */
#define LH_MEMORY_HEAP_BLOCK_FLAG_MASK lh_cast_static(lh_usize_t, LH_MEMORY_HEAP_BLOCK_ALIGN - 1U)

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the byte size of the physically preceding block.
 * @param self Block header to read (not ::lh_null).
 * @return Size in bytes of the previous physical block, or 0 for the first block.
 */
lh_usize_t
lh_memory_heap_block_get_prev_size(const lh_memory_heap_block_t *self);

/**
 * @brief Store the byte size of the physically preceding block.
 * @param self      Block header to modify (not ::lh_null).
 * @param prev_size Size in bytes of the previous physical block (0 if first).
 */
lh_void
lh_memory_heap_block_set_prev_size(lh_memory_heap_block_t *self, lh_usize_t prev_size);

/**
 * @brief Read the raw packed @c meta word (aligned size plus flag bits).
 * @param self Block header to read (not ::lh_null).
 * @return Packed metadata word.
 */
lh_usize_t
lh_memory_heap_block_get_meta(const lh_memory_heap_block_t *self);

/**
 * @brief Write the raw packed @c meta word (aligned size plus flag bits).
 * @param self Block header to modify (not ::lh_null).
 * @param meta Packed metadata word.
 */
lh_void
lh_memory_heap_block_set_meta(lh_memory_heap_block_t *self, lh_usize_t meta);

/**
 * @brief Extract the total byte size (header + payload) of @p self.
 * @param self Block header to read (not ::lh_null).
 * @return Aligned block size in bytes (0 for the end sentinel).
 */
lh_usize_t
lh_memory_heap_block_get_size(const lh_memory_heap_block_t *self);

/**
 * @brief Check whether @p self is marked free.
 * @param self Block header to inspect (not ::lh_null).
 * @return ::lh_bool_true if @c LH_MEMORY_HEAP_BLOCK_FLAG_FREE is set.
 */
lh_bool_t
lh_memory_heap_block_is_free(const lh_memory_heap_block_t *self);

/**
 * @brief Check whether @p self is the heap's end sentinel header.
 * @param self Block header to inspect (not ::lh_null).
 * @return ::lh_bool_true if @c LH_MEMORY_HEAP_BLOCK_FLAG_SENTINEL is set.
 */
lh_bool_t
lh_memory_heap_block_is_sentinel(const lh_memory_heap_block_t *self);

/**
 * @brief Encode @p size, @p is_free, and @p is_sentinel into @p self->meta.
 * @param self        Block header to modify (not ::lh_null).
 * @param size        Aligned block size in bytes (multiple of ::LH_MEMORY_HEAP_BLOCK_ALIGN).
 * @param is_free     ::lh_bool_true to mark the block free.
 * @param is_sentinel ::lh_bool_true to mark the block as the end sentinel.
 */
lh_void
lh_memory_heap_block_set_state(lh_memory_heap_block_t *self, lh_usize_t size, lh_bool_t is_free,
                               lh_bool_t is_sentinel);

/**
 * @brief Obtain the user payload pointer located immediately after @p self.
 * @param self Block header (not ::lh_null).
 * @return Pointer to the start of the payload region.
 */
lh_ptr
lh_memory_heap_block_get_data(lh_memory_heap_block_t *self);

/**
 * @brief Recover the block header from a user payload pointer returned earlier.
 * @param data Non-null payload pointer previously returned by the heap.
 * @return Pointer to the owning ::lh_memory_heap_block_t header.
 */
lh_memory_heap_block_t *
lh_memory_heap_block_from_data(lh_ptr data);

/**
 * @brief Return the physically preceding block header, or ::lh_null if first.
 * @param self Block header (not ::lh_null).
 * @return Pointer to the preceding block header, or ::lh_null when `prev_size == 0`.
 */
lh_memory_heap_block_t *
lh_memory_heap_block_get_prev_phys(lh_memory_heap_block_t *self);

/**
 * @brief Update only the free flag of @p self, preserving its size and sentinel state.
 * @param self    Block header to modify (not ::lh_null).
 * @param is_free ::lh_bool_true to mark free, ::lh_bool_false to mark allocated.
 */
lh_void
lh_memory_heap_block_set_free(lh_memory_heap_block_t *self, lh_bool_t is_free);

/**
 * @brief Return the usable payload capacity in bytes of @p self.
 * @param self Block header to read (not ::lh_null; must not be the end sentinel).
 * @return Block size minus ::LH_MEMORY_HEAP_BLOCK_HEADER_SIZE.
 */
lh_usize_t
lh_memory_heap_block_get_payload_size(const lh_memory_heap_block_t *self);

/**
 * @brief Return the physically following block header, or ::lh_null on the end sentinel.
 * @param self Block header (not ::lh_null).
 * @return Next adjacent block header (possibly the end sentinel), or ::lh_null if @p self
 *         is already the end sentinel.
 */
lh_memory_heap_block_t *
lh_memory_heap_block_get_next_phys(lh_memory_heap_block_t *self);

/**
 * @brief Compute the aligned total block size required for a payload of @p size bytes.
 *
 * Rounds `LH_MEMORY_HEAP_BLOCK_HEADER_SIZE + size` up to a multiple of
 * ::LH_MEMORY_HEAP_BLOCK_ALIGN, clamped below by ::LH_MEMORY_HEAP_BLOCK_MIN_SIZE.
 *
 * @param size           Requested user payload size in bytes.
 * @param out_block_size Receives the required total block size on success (not ::lh_null).
 * @return ::lh_bool_true on success, or ::lh_bool_false if @p size overflows ::lh_usize_t.
 */
lh_bool_t
lh_memory_heap_block_try_align_request(lh_usize_t size, lh_usize_t *out_block_size);

/**
 * @brief Split @p self into a leading block of @p needed_size bytes and a trailing remainder.
 *
 * If the remaining bytes are at least ::LH_MEMORY_HEAP_BLOCK_MIN_SIZE, trims @p self to
 * @p needed_size, constructs a detached non-free trailing header in the remainder, and
 * updates the subsequent physical block's @c prev_size to match the remainder. Otherwise
 * leaves @p self whole and returns ::lh_null.
 *
 * @param self        Allocated or detached non-sentinel block of size >= @p needed_size.
 * @param needed_size Aligned byte size to keep in @p self.
 * @return Pointer to the trailing remainder block header, or ::lh_null if no split occurred.
 */
lh_memory_heap_block_t *
lh_memory_heap_block_split(lh_memory_heap_block_t *self, lh_usize_t needed_size);

/**
 * @brief Absorb the adjacent following block @p next into @p self.
 *
 * Adds @p next's size into @p self (clearing free/sentinel flags on @p self) and
 * updates the subsequent physical block's @c prev_size to match the new merged size.
 * @p next must already be unlinked from any free list and be physically equal to
 * `lh_memory_heap_block_get_next_phys(self)`.
 *
 * @param self Preceding block header to enlarge (not ::lh_null).
 * @param next Immediately following non-sentinel block header to absorb (not ::lh_null).
 */
lh_void
lh_memory_heap_block_merge_next(lh_memory_heap_block_t *self, lh_memory_heap_block_t *next);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MEMORY_HEAP_BLOCK_H */
