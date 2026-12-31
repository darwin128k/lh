/**
 * @file array.h
 * @brief Growable, heap-owning typed array (::lh_array_t).
 *
 * An array owns a typed, heap-allocated block (::lh_memory_typed_allocated_t)
 * whose bounds always describe the full allocated @c capacity, plus a
 * @c size field tracking how many of those slots are actually in use
 * (@c size <= capacity). Growing @c size past the current capacity
 * reallocates the underlying block.
 *
 * The block comes from the runtime allocator (::lh_array_init) or from an
 * allocator the caller names (::lh_array_init_by): a memory tree, a module's
 * sandbox, an arena. Every growth and the final free go through that one
 * allocator, which must outlive the array.
 *
 * @see lh_memory_typed_allocated_t
 */

#ifndef LH_ARRAY_H
#define LH_ARRAY_H

#include <lh/core/array/cb.h>
#include <lh/core/array/fields.h>
#include <lh/core/index/limits.h>
#include <lh/core/memory/typed/allocated.h>

/**
 * @def LH_ARRAY_INVALID
 * @brief What ::lh_array_index_of returns when the value is not found.
 */
#define LH_ARRAY_INVALID LH_UINDEX_T_MAX

/**
 * @struct lh_array
 * @brief Typed, growable array backed by a heap-allocated block. Fields via
 *        ::lh_array_fields.
 */
struct lh_array
{
    /** Members: ::lh_array_fields. */
    lh_array_fields(lh_memory_typed_allocated_t, lh_usize_t, lh_memory_allocator_t *);
};
/** @copybrief lh_array */
typedef struct lh_array lh_array_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Return a pointer to the @c typed field, after validating @p self.
 *
 * The single validation point for @c typed: every other function that needs
 * it goes through this (or ::lh_array_get_typed) instead of
 * checking @p self again and reaching into the field directly.
 *
 * @param self Array to inspect.
 */
lh_memory_typed_allocated_t *
lh_array_get_typed_mut(lh_array_t *self);

/**
 * @brief `const` counterpart to ::lh_array_get_typed_mut.
 * @param self Array to inspect.
 */
const lh_memory_typed_allocated_t *
lh_array_get_typed(const lh_array_t *self);

/**
 * @brief Return the number of elements currently in use.
 * @param self Array to inspect.
 */
lh_usize_t
lh_array_get_size(const lh_array_t *self);

/**
 * @brief Store the number of elements in use, without touching the block.
 *
 * @param self Array to update.
 * @param size New element count.
 *
 * @warning Unsafe — @p size is not checked against the capacity. Caller
 *          assumes full responsibility.
 */
lh_void
lh_array_set_size(lh_array_t *self, lh_usize_t size);

/**
 * @brief The allocator that makes, grows and frees the block of @p self.
 * @param self Array to inspect.
 */
lh_memory_allocator_t *
lh_array_get_allocator_mut(const lh_array_t *self);

/**
 * @brief Store the allocator of @p self, without touching the block.
 *
 * @warning Unsafe — the block (if any) must have come from @p allocator.
 *          Only ::lh_array_init_by calls it, on an array with no block.
 */
lh_void
lh_array_set_allocator(lh_array_t *self, lh_memory_allocator_t *allocator);

/**
 * @brief Compute the capacity @p self would grow to for a given minimum.
 *
 * No-op-equivalent when @p capacity already satisfies @p min_capacity (returns
 * @p capacity unchanged). Otherwise applies the array's amortized growth
 * policy: @c max(min_capacity, capacity * ::LH_LIBRARY_OPTION_ARRAY_GROWTH_FACTOR)
 * (or ::LH_LIBRARY_OPTION_ARRAY_INITIAL_CAPACITY when @p capacity is zero).
 *
 * This is a pure query — it performs no allocation. Callers can use it to
 * predict or replicate the exact capacity a future insertion would grow to,
 * without mutating an array.
 *
 * @param capacity     Current capacity.
 * @param min_capacity Minimum capacity that must be reached.
 * @return Capacity to reserve: @p capacity itself, or the grown capacity.
 */
lh_usize_t
lh_array_get_grown_capacity(lh_usize_t capacity, lh_usize_t min_capacity);

/**
 * @brief Return the number of elements the current allocation can hold.
 * @param self Array to inspect.
 */
lh_usize_t
lh_array_get_capacity(const lh_array_t *self);

/**
 * @brief Return the size in bytes of one element.
 * @param self Array to inspect.
 */
lh_usize_t
lh_array_get_type_size(const lh_array_t *self);

/**
 * @brief Return a pointer to the first element.
 * @param self Array to inspect.
 */
lh_ptr
lh_array_get_begin(const lh_array_t *self);

/**
 * @brief True when @p self has no elements in use.
 * @param self Array to inspect.
 */
lh_bool_t
lh_array_is_empty(const lh_array_t *self);

/**
 * @brief Drop every element in use without releasing the allocated block.
 *
 * Unlike ::lh_array_deinit, the current capacity is kept, so pushing back
 * afterwards does not need to reallocate.
 *
 * @param self Array to clear.
 */
lh_void
lh_array_clear(lh_array_t *self);

/**
 * @brief Initialize @p self as an empty array of elements sized @p type_size.
 *
 * No allocation happens until the array is grown.
 *
 * @param self      Array to initialize.
 * @param type_size Size of one element in bytes.
 */
lh_void
lh_array_init(lh_array_t *self, lh_usize_t type_size);

/**
 * @brief Initialize @p self as an empty array of @p type_size-byte elements
 *        whose block comes from @p allocator.
 *
 * Nothing is allocated yet. @p allocator must outlive the array: every growth
 * and ::lh_array_deinit go through it.
 *
 * @param self      Array to initialize.
 * @param type_size Size of one element, in bytes.
 * @param allocator The allocator of the block (not null).
 */
lh_void
lh_array_init_by(lh_array_t *self, lh_usize_t type_size, lh_memory_allocator_t *allocator);

/**
 * @brief Free the block owned by @p self and reset it to an empty array.
 *
 * Element type size is preserved; only the owned allocation is released.
 *
 * @param self Array to deinitialize.
 */
lh_void
lh_array_deinit(lh_array_t *self);

/**
 * @brief Ensure @p self can hold at least @p min_capacity elements.
 *
 * No-op when the current capacity is already sufficient. Otherwise reallocates
 * the underlying block to exactly @p min_capacity elements — this function
 * applies no growth strategy of its own; callers that need amortized growth
 * (for example an eventual push-back) compute the target size themselves and
 * call this with it.
 *
 * @param self         Array to grow.
 * @param min_capacity Minimum number of elements the array must be able to hold.
 */
lh_void
lh_array_reserve(lh_array_t *self, lh_usize_t min_capacity);

/**
 * @brief True when @p index addresses an element currently in use.
 *
 * Unlike the underlying typed storage (valid up to @c capacity), this checks
 * against @c size.
 *
 * @param self  Array to inspect.
 * @param index Index to validate.
 */
lh_bool_t
lh_array_is_valid_index(const lh_array_t *self, lh_uindex_t index);

/**
 * @brief Remove @p count elements starting at @p index, shifting later
 *        elements left by @p count.
 *
 * Capacity is kept. ::lh_array_erase is the single-element case.
 *
 * @param self  Array to remove from.
 * @param index First position to remove; `index + count` must be
 *              <= ::lh_array_get_size.
 * @param count Number of elements to remove.
 */
lh_void
lh_array_erase_of(lh_array_t *self, lh_uindex_t index, lh_usize_t count);

/**
 * @brief Return the bytes taken by the elements in use: size times type size.
 * @param self Array to inspect.
 */
lh_usize_t
lh_array_get_size_of_bytes(const lh_array_t *self);

/**
 * @brief Alias for ::lh_array_get_begin.
 * @param self Array to inspect.
 */
lh_ptr
lh_array_get_data(const lh_array_t *self);

/**
 * @brief Insert @p count contiguous elements at @p index, shifting later
 *        elements right by @p count, or return false without changing the array.
 *
 * The one real insertion primitive: ::lh_array_insert_of, ::lh_array_push_back_of,
 * ::lh_array_try_push_back_of and ::lh_array_insert are all expressed in terms
 * of this function. Grows the array at most once for the whole batch when
 * needed, via ::lh_array_get_grown_capacity and ::lh_array_try_reserve.
 * Passing @p index equal to the current size appends.
 *
 * @param self   Array to insert into.
 * @param index  Position to insert at; must be <= ::lh_array_get_size.
 * @param values Pointer to @p count contiguous values of the array's element
 *               type (not null unless @p count is 0); their bytes are copied
 *               into the new slots.
 * @param count  Number of elements to insert.
 * @return ::lh_bool_false when the array could not grow (the allocator
 *         refused); size, capacity and contents are then unchanged.
 *         ::lh_bool_true otherwise, also for @p count `0`.
 */
lh_bool_t
lh_array_try_insert_of(lh_array_t *self, lh_uindex_t index, const lh_ptr values, lh_usize_t count);

/**
 * @brief Insert @p count contiguous elements at @p index, shifting later
 *        elements right by @p count.
 *
 * The checked form of ::lh_array_try_insert_of: a refused growth fails with
 * ::lh_runtime_error_code_memory_not_allocated.
 *
 * @param self   Array to insert into.
 * @param index  Position to insert at; must be <= ::lh_array_get_size.
 * @param values Pointer to @p count contiguous values of the array's element
 *               type (not null unless @p count is 0); their bytes are copied
 *               into the new slots.
 * @param count  Number of elements to insert.
 */
lh_void
lh_array_insert_of(lh_array_t *self, lh_uindex_t index, const lh_ptr values, lh_usize_t count);

/**
 * @brief Append @p count contiguous elements to the end of @p self, or return
 *        false without changing the array.
 *
 * ::lh_array_try_insert_of at index ::lh_array_get_size.
 *
 * @param self   Array to append to.
 * @param values Pointer to @p count contiguous values of the array's element
 *               type (not null unless @p count is 0).
 * @param count  Number of elements to append.
 * @return ::lh_bool_false when the array could not grow; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_array_try_push_back_of(lh_array_t *self, const lh_ptr values, lh_usize_t count);

/**
 * @brief Return a pointer to the element at @p index.
 *
 * @param self  Array to index.
 * @param index Element index; must be < ::lh_array_get_size.
 * @return Pointer to the element's bytes.
 */
lh_ptr
lh_array_get_ptr(const lh_array_t *self, lh_uindex_t index);

/**
 * @brief Remove the last element, optionally copying it out first.
 *
 * @param self Array to shrink; must not be empty.
 * @param dst  Optional destination for the removed element's bytes, or
 *             ::lh_null to discard it.
 */
lh_void
lh_array_pop_back(lh_array_t *self, lh_ptr dst);

/**
 * @brief Remove the element at @p index, shifting later elements left by one.
 *
 * @param self  Array to remove from.
 * @param index Position to remove; must be < ::lh_array_get_size.
 * @param dst   Optional destination for the removed element's bytes, or
 *              ::lh_null to discard it.
 */
lh_void
lh_array_erase(lh_array_t *self, lh_uindex_t index, lh_ptr dst);

/**
 * @brief Shrink or grow @p self so ::lh_array_get_size equals @p n.
 *
 * Growing reserves capacity if needed and leaves new slots uninitialized.
 * Shrinking drops trailing elements without releasing capacity.
 *
 * @param self Array to resize.
 * @param n    New size in elements.
 */
lh_void
lh_array_resize(lh_array_t *self, lh_usize_t n);

/**
 * @brief Reverse the order of the elements in place.
 * @param self Array to reverse.
 */
lh_void
lh_array_reverse(lh_array_t *self);

/**
 * @brief Remove every element that @p cmp finds equal to the one kept before
 *        it, keeping the first of each run.
 *
 * After ::lh_array_sort with the same @p cmp, this leaves each distinct value
 * once. O(n); capacity is kept.
 *
 * @param self    Array to deduplicate.
 * @param cmp     Order of two elements; only `0` (equal) matters here.
 * @param context Passed to every @p cmp call.
 */
lh_void
lh_array_unique(lh_array_t *self, lh_array_cmp_cb cmp, lh_ptr context);

/**
 * @brief Keep only the elements for which @p pred returns true, in order.
 *
 * O(n); capacity is kept.
 *
 * @param self    Array to filter.
 * @param pred    Called once per element, front to back.
 * @param context Passed to every @p pred call.
 */
lh_void
lh_array_filter(lh_array_t *self, lh_array_pred_cb pred, lh_ptr context);

/**
 * @brief Return a pointer one past the last element in use.
 *
 * Unlike the underlying typed storage (whose end sits at @c capacity), this
 * reflects @c size, matching begin/end iteration idioms.
 *
 * @param self Array to inspect.
 */
lh_ptr
lh_array_get_end(const lh_array_t *self);

/**
 * @brief Append @p count contiguous elements to the end of @p self.
 *
 * Equivalent to ::lh_array_insert_of at index ::lh_array_get_size.
 *
 * @param self   Array to append to.
 * @param values Pointer to @p count contiguous values of the array's element
 *               type (not null unless @p count is 0); their bytes are copied
 *               into the new slots.
 * @param count  Number of elements to append.
 * @return Index of the first appended element (::lh_array_get_size before
 *         the call). Meaningful even when @p count is `0`: the position
 *         the (empty) batch would have started at.
 */
lh_uindex_t
lh_array_push_back_of(lh_array_t *self, const lh_ptr values, lh_usize_t count);

/**
 * @brief Insert @p value at @p index, shifting later elements right by one.
 *
 * Equivalent to ::lh_array_insert_of with a count of 1.
 *
 * @param self  Array to insert into.
 * @param index Position to insert at; must be <= ::lh_array_get_size.
 * @param value Pointer to a value of the array's element type (not null);
 *              its bytes are copied into the new slot.
 */
lh_void
lh_array_insert(lh_array_t *self, lh_uindex_t index, const lh_ptr value);

/**
 * @brief Index of the first element whose bytes equal @p value's.
 *
 * @param self  Array to search.
 * @param value Pointer to a value of the array's element type (not null).
 * @return Index of the match, or ::LH_ARRAY_INVALID when there is none.
 */
lh_uindex_t
lh_array_index_of(const lh_array_t *self, const lh_ptr value);

/**
 * @brief Set every element in use to a copy of @p value.
 *
 * Usually follows ::lh_array_resize, whose new slots are uninitialized.
 *
 * @param self  Array to fill.
 * @param value Pointer to a value of the array's element type (not null).
 */
lh_void
lh_array_fill(lh_array_t *self, const lh_ptr value);

/**
 * @brief Sort the elements by @p cmp: stable, O(n log n).
 *
 * Bottom-up merge sort; allocates a temporary block of ::lh_array_get_size
 * elements through the runtime allocator (none for fewer than 2 elements).
 *
 * @param self    Array to sort.
 * @param cmp     Order of two elements.
 * @param context Passed to every @p cmp call.
 */
lh_void
lh_array_sort(lh_array_t *self, lh_array_cmp_cb cmp, lh_ptr context);

/**
 * @brief Append @p value to the end of @p self, growing the array if needed.
 *
 * Equivalent to ::lh_array_push_back_of with a count of 1.
 *
 * @param self  Array to append to.
 * @param value Pointer to a value of the array's element type (not null);
 *              its bytes are copied into the new slot.
 * @return Index @p value was stored at (::lh_array_get_size before the call).
 */
lh_uindex_t
lh_array_push_back(lh_array_t *self, const lh_ptr value);

/**
 * @brief Replace @p self's elements with a copy of @p other.
 *
 * No-op when @p self is @p other. Both must have the same element size.
 *
 * @param self  Destination array.
 * @param other Source array.
 */
lh_void
lh_array_assign(lh_array_t *self, const lh_array_t *other);

/**
 * @brief Copy every element of @p other, in order, to the end of @p self.
 *
 * @p other is left untouched and may be @p self (the array is doubled). Both
 * must have the same element size.
 *
 * @param self  Array to append to.
 * @param other Array to copy from.
 */
lh_void
lh_array_append(lh_array_t *self, const lh_array_t *other);

/**
 * @brief True when some element's bytes equal @p value's.
 *
 * @param self  Array to search.
 * @param value Pointer to a value of the array's element type (not null).
 */
lh_bool_t
lh_array_contains(const lh_array_t *self, const lh_ptr value);

/**
 * @brief Move every element of @p other, in order, to the end of @p self,
 *        leaving @p other empty.
 *
 * When @p self is empty, it simply takes over @p other's block: nothing is
 * copied and @p other ends up with no allocation. Otherwise the elements are
 * appended as by ::lh_array_append and @p other is cleared (keeping its
 * capacity). No-op when @p self is @p other. Both must have the same element
 * size.
 *
 * @param self  Array to move into.
 * @param other Array to drain.
 */
lh_void
lh_array_merge(lh_array_t *self, lh_array_t *other);

/**
 * @brief Reserve at least min_capacity slots, or return false without changing the array.
 *
 * Grows the underlying block to exactly @p min_capacity elements when it must grow;
 * there is no growth strategy here (::lh_array_get_grown_capacity computes the
 * amortized target for the inserting forms, this does not). The array's own
 * allocator is used — ::lh_array_init's runtime allocator unless
 * ::lh_array_set_allocator replaced it. Size is unchanged: reserved slots are
 * capacity, not elements, and hold no values until the array writes them. On
 * allocation failure or on a byte-size overflow the array is left exactly as it
 * was — same size, capacity and contents — and ::lh_bool_false is returned. No
 * allocation happens when the current capacity already suffices; that case
 * returns true.
 *
 * @param self          Array to reserve capacity for (not null).
 * @param min_capacity  Minimum number of elements the array must be able to hold.
 *
 * @return ::lh_bool_true when capacity is at least @p min_capacity (allocating
 *         only if it had to grow), ::lh_bool_false when the block could not be
 *         resized — allocation failure or a byte count that overflows ::lh_usize_t —
 *         in which case the array is unchanged.
 */
lh_bool_t
lh_array_try_reserve(lh_array_t *self, lh_usize_t min_capacity);

LH_COMPILER_EXTERN_C_END

#endif /* LH_ARRAY_H */
