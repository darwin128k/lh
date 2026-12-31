/**
 * @file heap.h
 * @brief General-purpose variable-size allocator (::lh_memory_heap_t) over a caller-owned buffer.
 *
 * Manages a caller-provided static or arena buffer with immediate boundary-tag
 * coalescing on free, two-level segregated free lists (::LH_MEMORY_HEAP_FL_COUNT
 * power-of-two first-level classes subdivided into ::LH_MEMORY_HEAP_SL_COUNT
 * linear sub-buckets), and in-place shrinking/growing on reallocation.
 *
 * The caller owns the backing buffer and the ::lh_memory_heap_t control object;
 * nothing inside this module touches the OS heap or dynamic allocation. Use
 * ::lh_memory_heap_init_allocator to plug a heap directly into an
 * ::lh_memory_allocator_t (`lh_runtime_allocator`, containers, `lh/gl`, ...).
 */

#ifndef LH_MEMORY_HEAP_H
#define LH_MEMORY_HEAP_H

#include <lh/core/memory/allocator.h>
#include <lh/core/memory/heap/block.h>
#include <lh/core/memory/heap/fields.h>

/**
 * @struct lh_memory_heap
 * @brief Stateful variable-size memory heap operating over a caller's buffer.
 *
 * When uninitialized (or reset with ::lh_memory_heap_deinit), `begin` and `end`
 * are ::lh_null and `total_size`/`free_size` are zero. Public typedef:
 * ::lh_memory_heap_t.
 */
struct lh_memory_heap
{
    /** Members: ::lh_memory_heap_fields. */
    lh_memory_heap_fields(lh_ptr, lh_usize_t, lh_u32_t, lh_u8_t, lh_memory_heap_block_t *);
};
/** @copybrief lh_memory_heap */
typedef struct lh_memory_heap lh_memory_heap_t;

/**
 * @def LH_MEMORY_HEAP_MIN_BUFFER_SIZE
 * @brief Minimum aligned bytes required for a usable heap (one minimum block
 *        plus the end sentinel header; an unaligned caller buffer may spend up to
 *        `LH_MEMORY_HEAP_BLOCK_ALIGN - 1` leading bytes on alignment padding).
 */
#define LH_MEMORY_HEAP_MIN_BUFFER_SIZE                                                             \
    lh_cast_static(lh_usize_t, LH_MEMORY_HEAP_BLOCK_MIN_SIZE + LH_MEMORY_HEAP_BLOCK_HEADER_SIZE)

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the aligned start address of the managed buffer.
 * @param self Heap object to read (not ::lh_null).
 * @return Aligned arena begin pointer, or ::lh_null if uninitialized.
 */
lh_ptr
lh_memory_heap_get_begin(const lh_memory_heap_t *self);

/**
 * @brief Store the aligned start address of the managed buffer.
 * @param self  Heap object to modify (not ::lh_null).
 * @param begin Aligned arena begin pointer (or ::lh_null).
 */
lh_void
lh_memory_heap_set_begin(lh_memory_heap_t *self, lh_ptr begin);

/**
 * @brief Read the exclusive end address of the managed buffer.
 * @param self Heap object to read (not ::lh_null).
 * @return Arena end pointer, or ::lh_null if uninitialized.
 */
lh_ptr
lh_memory_heap_get_end(const lh_memory_heap_t *self);

/**
 * @brief Store the exclusive end address of the managed buffer.
 * @param self Heap object to modify (not ::lh_null).
 * @param end  Arena end pointer (or ::lh_null).
 */
lh_void
lh_memory_heap_set_end(lh_memory_heap_t *self, lh_ptr end);

/**
 * @brief Read total allocatable block capacity in bytes (excluding the end sentinel).
 * @param self Heap object to read (not ::lh_null).
 * @return Total managed capacity in bytes (header + payload), or 0 if uninitialized.
 */
lh_usize_t
lh_memory_heap_get_total_size(const lh_memory_heap_t *self);

/**
 * @brief Store total allocatable block capacity in bytes.
 * @param self       Heap object to modify (not ::lh_null).
 * @param total_size Managed capacity in bytes.
 */
lh_void
lh_memory_heap_set_total_size(lh_memory_heap_t *self, lh_usize_t total_size);

/**
 * @brief Read current sum of free block sizes in bytes (including their headers).
 * @param self Heap object to read (not ::lh_null).
 * @return Free bytes remaining in @p self.
 */
lh_usize_t
lh_memory_heap_get_free_size(const lh_memory_heap_t *self);

/**
 * @brief Store current sum of free block sizes in bytes.
 * @param self      Heap object to modify (not ::lh_null).
 * @param free_size Updated free byte total.
 */
lh_void
lh_memory_heap_set_free_size(lh_memory_heap_t *self, lh_usize_t free_size);

/**
 * @brief Read the first-level non-empty class bitmask.
 * @param self Heap object to read (not ::lh_null).
 * @return 32-bit occupancy bitmask indexed by first-level class @c fl.
 */
lh_u32_t
lh_memory_heap_get_fl_bitmap(const lh_memory_heap_t *self);

/**
 * @brief Write the first-level non-empty class bitmask.
 * @param self      Heap object to modify (not ::lh_null).
 * @param fl_bitmap New occupancy bitmask.
 */
lh_void
lh_memory_heap_set_fl_bitmap(lh_memory_heap_t *self, lh_u32_t fl_bitmap);

/**
 * @brief Read the second-level sub-bucket bitmask for first-level class @p fl.
 * @param self Heap object to read (not ::lh_null).
 * @param fl   First-level class index in <tt>[0, LH_MEMORY_HEAP_FL_COUNT)</tt>.
 * @return 4-bit occupancy mask for class @p fl.
 */
lh_u8_t
lh_memory_heap_get_sl_mask(const lh_memory_heap_t *self, lh_usize_t fl);

/**
 * @brief Write the second-level sub-bucket bitmask for first-level class @p fl.
 * @param self Heap object to modify (not ::lh_null).
 * @param fl   First-level class index in <tt>[0, LH_MEMORY_HEAP_FL_COUNT)</tt>.
 * @param mask New occupancy mask.
 */
lh_void
lh_memory_heap_set_sl_mask(lh_memory_heap_t *self, lh_usize_t fl, lh_u8_t mask);

/**
 * @brief Read the head block pointer of free-list bucket @p index.
 * @param self  Heap object to read (not ::lh_null).
 * @param index Linear bucket index in <tt>[0, LH_MEMORY_HEAP_BUCKET_COUNT)</tt>.
 * @return First free block in bucket @p index, or ::lh_null if empty.
 */
lh_memory_heap_block_t *
lh_memory_heap_get_bucket_head(const lh_memory_heap_t *self, lh_usize_t index);

/**
 * @brief Store the head block pointer of free-list bucket @p index.
 * @param self  Heap object to modify (not ::lh_null).
 * @param index Linear bucket index in <tt>[0, LH_MEMORY_HEAP_BUCKET_COUNT)</tt>.
 * @param head  New head block pointer (or ::lh_null).
 */
lh_void
lh_memory_heap_set_bucket_head(lh_memory_heap_t *self, lh_usize_t index,
                               lh_memory_heap_block_t *head);

/**
 * @brief Return bytes currently allocated (including per-block headers).
 * @param self Heap object to inspect (not ::lh_null).
 * @return `total_size - free_size`.
 */
lh_usize_t
lh_memory_heap_get_used_size(const lh_memory_heap_t *self);

/**
 * @brief Check whether @p self currently owns an initialized buffer.
 * @param self Heap object to inspect (not ::lh_null).
 * @return ::lh_bool_true if @p self has a non-null managed arena.
 */
lh_bool_t
lh_memory_heap_is_initialized(const lh_memory_heap_t *self);

/**
 * @brief Check whether @p ptr lies within the data-bearing region of @p self.
 * @param self Heap object to inspect (not ::lh_null).
 * @param ptr  Pointer to test (may be ::lh_null).
 * @return ::lh_bool_true if @p self is initialized and @p ptr falls inside
 *         the allocatable arena between the first block payload and end sentinel.
 */
lh_bool_t
lh_memory_heap_contains(const lh_memory_heap_t *self, const lh_ptr ptr);

/**
 * @brief Compute the zero-based index of the highest set bit in nonzero @p value.
 * @param value Nonzero unsigned size value.
 * @return Bit index of the most significant 1-bit.
 */
lh_usize_t
lh_memory_heap_msb(lh_usize_t value);

/**
 * @brief Flatten a two-level `(fl, sl)` bucket pair into a linear array index.
 * @param fl First-level class index in <tt>[0, LH_MEMORY_HEAP_FL_COUNT)</tt>.
 * @param sl Second-level sub-bucket index in <tt>[0, LH_MEMORY_HEAP_SL_COUNT)</tt>.
 * @return Linear bucket index in <tt>[0, LH_MEMORY_HEAP_BUCKET_COUNT)</tt>.
 */
lh_usize_t
lh_memory_heap_bucket_index(lh_usize_t fl, lh_usize_t sl);

/**
 * @brief Map a free block byte size (>= ::LH_MEMORY_HEAP_BLOCK_MIN_SIZE) to its `(fl, sl)` bucket.
 * @param size   Block size in bytes (multiple of ::LH_MEMORY_HEAP_BLOCK_ALIGN).
 * @param out_fl Receives the first-level class index (not ::lh_null).
 * @param out_sl Receives the second-level sub-bucket index (not ::lh_null).
 */
lh_void
lh_memory_heap_map_insert(lh_usize_t size, lh_usize_t *out_fl, lh_usize_t *out_sl);

/**
 * @brief Map a requested block size to the smallest `(fl, sl)` bucket guaranteed
 *        to hold blocks of at least @p size bytes (clamped to the top bucket).
 * @param size   Aligned requested block size in bytes (>= ::LH_MEMORY_HEAP_BLOCK_MIN_SIZE).
 * @param out_fl Receives the rounded-up first-level class index (not ::lh_null).
 * @param out_sl Receives the rounded-up second-level sub-bucket index (not ::lh_null).
 */
lh_void
lh_memory_heap_map_search(lh_usize_t size, lh_usize_t *out_fl, lh_usize_t *out_sl);

/**
 * @brief Locate the lowest non-empty `(fl, sl)` bucket at or above `(start_fl, start_sl)`.
 * @param self     Heap object to inspect (not ::lh_null).
 * @param start_fl Minimum first-level class index.
 * @param start_sl Minimum second-level sub-bucket index for @p start_fl.
 * @param out_fl   Receives the non-empty first-level class index (not ::lh_null).
 * @param out_sl   Receives the non-empty second-level sub-bucket index (not ::lh_null).
 * @return ::lh_bool_true if a non-empty bucket exists, or ::lh_bool_false otherwise.
 */
lh_bool_t
lh_memory_heap_find_suitable_bucket(const lh_memory_heap_t *self, lh_usize_t start_fl,
                                    lh_usize_t start_sl, lh_usize_t *out_fl, lh_usize_t *out_sl);

/**
 * @brief Scan a single `(fl, sl)` bucket list for the first free block >= @p needed_size.
 * @param self        Heap object to search (not ::lh_null).
 * @param fl          First-level class index.
 * @param sl          Second-level sub-bucket index.
 * @param needed_size Minimum total block size in bytes.
 * @return Matching free block header, or ::lh_null if none in that bucket is large enough.
 */
lh_memory_heap_block_t *
lh_memory_heap_scan_bucket(const lh_memory_heap_t *self, lh_usize_t fl, lh_usize_t sl,
                           lh_usize_t needed_size);

/**
 * @brief Find a free block of at least @p needed_size bytes using the bitmaps and buckets.
 * @param self        Heap object to search (not ::lh_null).
 * @param needed_size Aligned minimum total block size in bytes.
 * @return Suitable free block header (still linked in its bucket), or ::lh_null if none fits.
 */
lh_memory_heap_block_t *
lh_memory_heap_find_free_block(const lh_memory_heap_t *self, lh_usize_t needed_size);

/**
 * @brief Link @p block into its segregated free bucket, mark it free, and credit `free_size`.
 * @param self  Heap object to modify (not ::lh_null).
 * @param block Detached non-sentinel block header to publish as free (not ::lh_null).
 */
lh_void
lh_memory_heap_insert_free_block(lh_memory_heap_t *self, lh_memory_heap_block_t *block);

/**
 * @brief Unlink @p block from its segregated free bucket, clear free flag, and debit `free_size`.
 * @param self  Heap object to modify (not ::lh_null).
 * @param block Currently free block header linked in @p self (not ::lh_null).
 */
lh_void
lh_memory_heap_remove_free_block(lh_memory_heap_t *self, lh_memory_heap_block_t *block);

/**
 * @brief Reset @p self to the empty uninitialized state without modifying caller memory.
 * @param self Heap object to reset (not ::lh_null).
 */
lh_void
lh_memory_heap_deinit(lh_memory_heap_t *self);

/**
 * @brief Initialize @p self over caller buffer [@p buffer, @p buffer + @p size).
 *
 * Aligns the usable range to ::LH_MEMORY_HEAP_BLOCK_ALIGN, installs a single
 * initial free block covering the aligned span, and appends an end sentinel.
 * On failure resets @p self to uninitialized and returns ::lh_bool_false.
 *
 * @param self   Heap object to initialize (not ::lh_null).
 * @param buffer Caller-owned buffer (must outlive allocations made from @p self).
 * @param size   Byte length of @p buffer.
 * @return ::lh_bool_true on success, or ::lh_bool_false if @p buffer is ::lh_null
 *         or too small after alignment to hold ::LH_MEMORY_HEAP_MIN_BUFFER_SIZE bytes.
 */
lh_bool_t
lh_memory_heap_try_init(lh_memory_heap_t *self, lh_ptr buffer, lh_usize_t size);

/**
 * @brief Initialize @p self over caller buffer [@p buffer, @p buffer + @p size),
 *        raising a runtime error on invalid buffer or insufficient capacity.
 *
 * @param self   Heap object to initialize (not ::lh_null).
 * @param buffer Caller-owned buffer.
 * @param size   Byte length of @p buffer.
 * @fails ::lh_runtime_error_code_invalid_argument
 *        ::lh_memory_heap_try_init returned ::lh_bool_false.
 */
lh_void
lh_memory_heap_init(lh_memory_heap_t *self, lh_ptr buffer, lh_usize_t size);

/**
 * @brief Allocate at least @p size bytes of aligned payload memory without aborting on OOM.
 *
 * A zero @p size yields a minimum-size valid block that can be freed normally.
 * Remainder space of at least ::LH_MEMORY_HEAP_BLOCK_MIN_SIZE is split and
 * returned to the free lists.
 *
 * @param self Heap object to allocate from (not ::lh_null).
 * @param size Requested payload size in bytes.
 * @return Aligned payload pointer, or ::lh_null if @p self is uninitialized,
 *         @p size overflows, or no large enough free block is available.
 */
lh_ptr
lh_memory_heap_try_alloc(lh_memory_heap_t *self, lh_usize_t size);

/**
 * @brief Allocate at least @p size bytes from @p self, failing on runtime check if unavailable.
 *
 * @param self Heap object to allocate from (not ::lh_null).
 * @param size Requested payload size in bytes.
 * @return Aligned payload pointer (never ::lh_null).
 * @fails ::lh_runtime_error_code_memory_not_allocated
 *        ::lh_memory_heap_try_alloc returned ::lh_null.
 */
lh_ptr
lh_memory_heap_alloc(lh_memory_heap_t *self, lh_usize_t size);

/**
 * @brief Free a payload pointer previously returned by @p self, coalescing neighbors.
 *
 * Passing ::lh_null is a no-op. Any non-null pointer must currently be an active
 * allocation owned by @p self; adjacent free physical blocks on either or both
 * sides are merged immediately.
 *
 * @param self Heap object that owns @p ptr (not ::lh_null).
 * @param ptr  Payload pointer returned by alloc/realloc, or ::lh_null.
 */
lh_void
lh_memory_heap_dealloc(lh_memory_heap_t *self, lh_ptr ptr);

/**
 * @brief Resize an existing allocation in @p self without aborting on OOM.
 *
 * - If @p new_size is 0, frees @p ptr (if non-null) and returns ::lh_null.
 * - If @p ptr is ::lh_null, behaves like ::lh_memory_heap_try_alloc.
 * - Shrinks or absorbs a free right neighbor in place whenever possible,
 *   otherwise allocates a new block, copies leading bytes, and frees @p ptr.
 * - On failure returns ::lh_null and leaves @p ptr valid and unmodified.
 *
 * @param self     Heap object that owns @p ptr (not ::lh_null).
 * @param ptr      Existing payload pointer or ::lh_null.
 * @param new_size Desired payload size in bytes.
 * @return Pointer to the resized payload (possibly @p ptr), or ::lh_null on failure
 *         or when @p new_size is 0.
 */
lh_ptr
lh_memory_heap_try_realloc(lh_memory_heap_t *self, lh_ptr ptr, lh_usize_t new_size);

/**
 * @brief Resize an existing allocation in @p self, failing on runtime check if OOM.
 *
 * @param self     Heap object that owns @p ptr (not ::lh_null).
 * @param ptr      Existing payload pointer or ::lh_null.
 * @param new_size Desired payload size in bytes.
 * @return Pointer to the resized payload, or ::lh_null when @p new_size is 0.
 * @fails ::lh_runtime_error_code_memory_not_allocated
 *        @p new_size is positive and ::lh_memory_heap_try_realloc returned ::lh_null.
 */
lh_ptr
lh_memory_heap_realloc(lh_memory_heap_t *self, lh_ptr ptr, lh_usize_t new_size);

/**
 * @brief ::lh_memory_allocator_alloc_fn callback adapter delegating to ::lh_memory_heap_try_alloc.
 * @param self Pointer to an ::lh_memory_heap_t instance.
 * @param size Requested payload size in bytes.
 * @return Allocated payload pointer, or ::lh_null on failure.
 */
lh_ptr
lh_memory_heap_allocator_alloc(lh_self_ptr self, lh_usize_t size);

/**
 * @brief ::lh_memory_allocator_dealloc_fn callback adapter delegating to ::lh_memory_heap_dealloc.
 * @param self Pointer to an ::lh_memory_heap_t instance.
 * @param ptr  Payload pointer to release, or ::lh_null.
 */
lh_void
lh_memory_heap_allocator_dealloc(lh_self_ptr self, lh_ptr ptr);

/**
 * @brief ::lh_memory_allocator_realloc_fn callback adapter delegating to
 * ::lh_memory_heap_try_realloc.
 * @param self     Pointer to an ::lh_memory_heap_t instance.
 * @param ptr      Existing payload pointer, or ::lh_null.
 * @param old_size Ignored (the heap block header stores exact size).
 * @param new_size Desired payload size in bytes.
 * @return Resized payload pointer, or ::lh_null on failure or @p new_size == 0.
 */
lh_ptr
lh_memory_heap_allocator_realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size,
                                 lh_usize_t new_size);

/**
 * @brief Wire @p allocator to use @p self as its backing heap and context.
 *
 * Sets @c alloc_cb, @c dealloc_cb, @c realloc_cb, and @c context on @p allocator.
 * @p self must outlive every allocation served through @p allocator.
 *
 * @param self      Heap object to attach (not ::lh_null).
 * @param allocator Target allocator interface to configure (not ::lh_null).
 */
lh_void
lh_memory_heap_init_allocator(lh_memory_heap_t *self, lh_memory_allocator_t *allocator);

LH_COMPILER_EXTERN_C_END

#endif /* LH_MEMORY_HEAP_H */
