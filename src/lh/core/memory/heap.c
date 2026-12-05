#include <lh/core/assert.h>
#include <lh/core/attribute/unused.h>
#include <lh/core/bit/ops.h>
#include <lh/core/bit/scan.h>
#include <lh/core/math.h>
#include <lh/core/memory/heap.h>
#include <lh/core/memory/heap/node.h>
#include <lh/core/memory/std.h>
#include <lh/core/null.h>
#include <lh/core/size/limits.h>
#include <lh/core/util/addr.h>
#include <lh/core/util/interval.h>
#include <lh/core/util/ptr.h>
#include <lh/core/util/return.h>

lh_ptr
lh_memory_heap_get_begin(const lh_memory_heap_t *self)
{
    lh_assert_runtime_ref(self);
    return self->begin;
}

lh_void
lh_memory_heap_set_begin(lh_memory_heap_t *self, lh_ptr begin)
{
    lh_assert_runtime_ref(self);
    self->begin = begin;
}

lh_ptr
lh_memory_heap_get_end(const lh_memory_heap_t *self)
{
    lh_assert_runtime_ref(self);
    return self->end;
}

lh_void
lh_memory_heap_set_end(lh_memory_heap_t *self, lh_ptr end)
{
    lh_assert_runtime_ref(self);
    self->end = end;
}

lh_usize_t
lh_memory_heap_get_total_size(const lh_memory_heap_t *self)
{
    lh_assert_runtime_ref(self);
    return self->total_size;
}

lh_void
lh_memory_heap_set_total_size(lh_memory_heap_t *self, lh_usize_t total_size)
{
    lh_assert_runtime_ref(self);
    self->total_size = total_size;
}

lh_usize_t
lh_memory_heap_get_free_size(const lh_memory_heap_t *self)
{
    lh_assert_runtime_ref(self);
    return self->free_size;
}

lh_void
lh_memory_heap_set_free_size(lh_memory_heap_t *self, lh_usize_t free_size)
{
    lh_assert_runtime_ref(self);
    self->free_size = free_size;
}

lh_u32_t
lh_memory_heap_get_fl_bitmap(const lh_memory_heap_t *self)
{
    lh_assert_runtime_ref(self);
    return self->fl_bitmap;
}

lh_void
lh_memory_heap_set_fl_bitmap(lh_memory_heap_t *self, lh_u32_t fl_bitmap)
{
    lh_assert_runtime_ref(self);
    self->fl_bitmap = fl_bitmap;
}

lh_u8_t
lh_memory_heap_get_sl_mask(const lh_memory_heap_t *self, lh_usize_t fl)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime(lh_math_lt(fl, LH_MEMORY_HEAP_FL_COUNT), lh_runtime_error_code_out_of_range);
    return self->sl_bitmap[fl];
}

lh_void
lh_memory_heap_set_sl_mask(lh_memory_heap_t *self, lh_usize_t fl, lh_u8_t mask)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime(lh_math_lt(fl, LH_MEMORY_HEAP_FL_COUNT), lh_runtime_error_code_out_of_range);
    self->sl_bitmap[fl] = mask;
}

lh_memory_heap_block_t *
lh_memory_heap_get_bucket_head(const lh_memory_heap_t *self, lh_usize_t index)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime(lh_math_lt(index, LH_MEMORY_HEAP_BUCKET_COUNT),
                      lh_runtime_error_code_out_of_range);
    return self->buckets[index];
}

lh_void
lh_memory_heap_set_bucket_head(lh_memory_heap_t *self, lh_usize_t index,
                               lh_memory_heap_block_t *head)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime(lh_math_lt(index, LH_MEMORY_HEAP_BUCKET_COUNT),
                      lh_runtime_error_code_out_of_range);
    self->buckets[index] = head;
}

lh_usize_t
lh_memory_heap_get_used_size(const lh_memory_heap_t *self)
{
    return lh_math_sub(lh_memory_heap_get_total_size(self), lh_memory_heap_get_free_size(self));
}

lh_bool_t
lh_memory_heap_is_initialized(const lh_memory_heap_t *self)
{
    return lh_ptr_is_set(lh_memory_heap_get_begin(self));
}

lh_bool_t
lh_memory_heap_contains(const lh_memory_heap_t *self, const lh_ptr ptr)
{
    lh_return_if(lh_ptr_is_null(ptr), lh_bool_false);

    lh_ptr const begin = lh_memory_heap_get_begin(self);
    lh_return_if(lh_ptr_is_null(begin), lh_bool_false);

    lh_ptr const data_begin =
        lh_ptr_add_by_offset(lh_void, begin, LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
    lh_ptr const data_end = lh_ptr_sub_by_offset(lh_void, lh_memory_heap_get_end(self),
                                                 LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
    return lh_ptr_ge(ptr, data_begin) && lh_ptr_lt(ptr, data_end);
}

lh_usize_t
lh_memory_heap_msb(lh_usize_t value)
{
    lh_assert_runtime(lh_math_is_positive(value), lh_runtime_error_code_invalid_argument);
    if (sizeof(lh_usize_t) > 4U)
    {
        return lh_bit_scan_reverse_u64(lh_cast_static(lh_u64_t, value));
    }
    return lh_bit_scan_reverse_u32(lh_cast_static(lh_u32_t, value));
}

lh_usize_t
lh_memory_heap_bucket_index(lh_usize_t fl, lh_usize_t sl)
{
    return lh_math_add(lh_math_mul(fl, LH_MEMORY_HEAP_SL_COUNT), sl);
}

lh_void
lh_memory_heap_map_insert(lh_usize_t size, lh_usize_t *out_fl, lh_usize_t *out_sl)
{
    const lh_usize_t min_log2 =
        lh_bit_scan_reverse_u32(lh_cast_static(lh_u32_t, LH_MEMORY_HEAP_BLOCK_MIN_SIZE));
    const lh_usize_t msb = lh_memory_heap_msb(size);
    const lh_usize_t fl = lh_math_sub(msb, min_log2);

    if (lh_math_ge(fl, LH_MEMORY_HEAP_FL_COUNT))
    {
        lh_ptr_deref(out_fl) = LH_MEMORY_HEAP_FL_COUNT - 1U;
        lh_ptr_deref(out_sl) = LH_MEMORY_HEAP_SL_COUNT - 1U;
        return;
    }

    lh_ptr_deref(out_fl) = fl;
    lh_ptr_deref(out_sl) = lh_bit_and(lh_bit_shr(size, lh_math_sub(msb, LH_MEMORY_HEAP_SL_LOG2)),
                                      lh_cast_static(lh_usize_t, LH_MEMORY_HEAP_SL_COUNT - 1U));
}

lh_void
lh_memory_heap_map_search(lh_usize_t size, lh_usize_t *out_fl, lh_usize_t *out_sl)
{
    const lh_usize_t min_log2 =
        lh_bit_scan_reverse_u32(lh_cast_static(lh_u32_t, LH_MEMORY_HEAP_BLOCK_MIN_SIZE));
    const lh_usize_t msb = lh_memory_heap_msb(size);
    const lh_usize_t fl = lh_math_sub(msb, min_log2);

    if (lh_math_ge(fl, LH_MEMORY_HEAP_FL_COUNT))
    {
        lh_ptr_deref(out_fl) = LH_MEMORY_HEAP_FL_COUNT - 1U;
        lh_ptr_deref(out_sl) = LH_MEMORY_HEAP_SL_COUNT - 1U;
        return;
    }

    const lh_usize_t step_mask = lh_math_sub_one(
        lh_bit_shl(lh_cast_static(lh_usize_t, 1U), lh_math_sub(msb, LH_MEMORY_HEAP_SL_LOG2)));
    lh_memory_heap_map_insert(lh_math_add(size, step_mask), out_fl, out_sl);
}

lh_bool_t
lh_memory_heap_find_suitable_bucket(const lh_memory_heap_t *self, lh_usize_t start_fl,
                                    lh_usize_t start_sl, lh_usize_t *out_fl, lh_usize_t *out_sl)
{
    lh_u8_t sl_map = lh_bit_and(lh_memory_heap_get_sl_mask(self, start_fl),
                                lh_cast_static(lh_u8_t, lh_bit_shl(0x0FU, start_sl)));
    lh_usize_t fl = start_fl;

    if (lh_math_is_zero(sl_map))
    {
        const lh_u32_t fl_mask =
            lh_bit_shl(lh_cast_static(lh_u32_t, 0xFFFFFFFFU), lh_math_add_one(start_fl));
        const lh_u32_t fl_map = lh_bit_and(lh_memory_heap_get_fl_bitmap(self), fl_mask);
        lh_return_if(lh_math_is_zero(fl_map), lh_bool_false);

        fl = lh_bit_scan_forward_u32(fl_map);
        sl_map = lh_memory_heap_get_sl_mask(self, fl);
    }

    lh_ptr_deref(out_fl) = fl;
    lh_ptr_deref(out_sl) = lh_bit_scan_forward_u8(sl_map);
    return lh_bool_true;
}

lh_memory_heap_block_t *
lh_memory_heap_scan_bucket(const lh_memory_heap_t *self, lh_usize_t fl, lh_usize_t sl,
                           lh_usize_t needed_size)
{
    lh_memory_heap_block_t *cur =
        lh_memory_heap_get_bucket_head(self, lh_memory_heap_bucket_index(fl, sl));

    while (lh_ptr_is_set(cur))
    {
        lh_return_if(lh_math_ge(lh_memory_heap_block_get_size(cur), needed_size), cur);
        cur = lh_memory_heap_node_get_next(lh_memory_heap_node_from_block(cur));
    }

    return lh_null;
}

lh_memory_heap_block_t *
lh_memory_heap_find_free_block(const lh_memory_heap_t *self, lh_usize_t needed_size)
{
    lh_usize_t search_fl = 0U;
    lh_usize_t search_sl = 0U;
    lh_memory_heap_map_search(needed_size, &search_fl, &search_sl);

    lh_usize_t found_fl = 0U;
    lh_usize_t found_sl = 0U;
    if (lh_memory_heap_find_suitable_bucket(self, search_fl, search_sl, &found_fl, &found_sl))
    {
        if (lh_math_lt(found_fl, LH_MEMORY_HEAP_FL_COUNT - 1U) ||
            lh_math_lt(found_sl, LH_MEMORY_HEAP_SL_COUNT - 1U))
        {
            return lh_memory_heap_get_bucket_head(self,
                                                  lh_memory_heap_bucket_index(found_fl, found_sl));
        }

        lh_memory_heap_block_t *top_match =
            lh_memory_heap_scan_bucket(self, found_fl, found_sl, needed_size);
        lh_return_if(lh_ptr_is_set(top_match), top_match);
    }

    lh_usize_t exact_fl = 0U;
    lh_usize_t exact_sl = 0U;
    lh_memory_heap_map_insert(needed_size, &exact_fl, &exact_sl);
    return lh_memory_heap_scan_bucket(self, exact_fl, exact_sl, needed_size);
}

lh_void
lh_memory_heap_insert_free_block(lh_memory_heap_t *self, lh_memory_heap_block_t *block)
{
    const lh_usize_t size = lh_memory_heap_block_get_size(block);
    lh_usize_t fl = 0U;
    lh_usize_t sl = 0U;
    lh_memory_heap_map_insert(size, &fl, &sl);

    const lh_usize_t index = lh_memory_heap_bucket_index(fl, sl);
    lh_memory_heap_block_t *head = lh_memory_heap_get_bucket_head(self, index);
    lh_memory_heap_node_t *node = lh_memory_heap_node_from_block(block);

    lh_memory_heap_node_set_prev(node, lh_null);
    lh_memory_heap_node_set_next(node, head);
    if (lh_ptr_is_set(head))
    {
        lh_memory_heap_node_set_prev(lh_memory_heap_node_from_block(head), block);
    }

    lh_memory_heap_set_bucket_head(self, index, block);
    lh_memory_heap_set_sl_mask(self, fl,
                               lh_bit_or(lh_memory_heap_get_sl_mask(self, fl),
                                         lh_cast_static(lh_u8_t, lh_bit_shl(1U, sl))));
    lh_memory_heap_set_fl_bitmap(self, lh_bit_or(lh_memory_heap_get_fl_bitmap(self),
                                                 lh_bit_shl(lh_cast_static(lh_u32_t, 1U), fl)));
    lh_memory_heap_block_set_free(block, lh_bool_true);
    lh_memory_heap_set_free_size(self, lh_math_add(lh_memory_heap_get_free_size(self), size));
}

lh_void
lh_memory_heap_remove_free_block(lh_memory_heap_t *self, lh_memory_heap_block_t *block)
{
    const lh_usize_t size = lh_memory_heap_block_get_size(block);
    lh_usize_t fl = 0U;
    lh_usize_t sl = 0U;
    lh_memory_heap_map_insert(size, &fl, &sl);

    lh_memory_heap_node_t *node = lh_memory_heap_node_from_block(block);
    lh_memory_heap_block_t *prev = lh_memory_heap_node_get_prev(node);
    lh_memory_heap_block_t *next = lh_memory_heap_node_get_next(node);

    if (lh_ptr_is_set(prev))
    {
        lh_memory_heap_node_set_next(lh_memory_heap_node_from_block(prev), next);
    }
    else
    {
        lh_memory_heap_set_bucket_head(self, lh_memory_heap_bucket_index(fl, sl), next);
        if (lh_ptr_is_null(next))
        {
            const lh_u8_t sl_mask =
                lh_bit_and(lh_memory_heap_get_sl_mask(self, fl),
                           lh_bit_not(lh_cast_static(lh_u8_t, lh_bit_shl(1U, sl))));
            lh_memory_heap_set_sl_mask(self, fl, sl_mask);
            if (lh_math_is_zero(sl_mask))
            {
                lh_memory_heap_set_fl_bitmap(
                    self, lh_bit_and(lh_memory_heap_get_fl_bitmap(self),
                                     lh_bit_not(lh_bit_shl(lh_cast_static(lh_u32_t, 1U), fl))));
            }
        }
    }

    if (lh_ptr_is_set(next))
    {
        lh_memory_heap_node_set_prev(lh_memory_heap_node_from_block(next), prev);
    }

    lh_memory_heap_node_init(node);
    lh_memory_heap_block_set_free(block, lh_bool_false);
    lh_memory_heap_set_free_size(self, lh_math_sub(lh_memory_heap_get_free_size(self), size));
}

lh_void
lh_memory_heap_deinit(lh_memory_heap_t *self)
{
    lh_memory_heap_set_begin(self, lh_null);
    lh_memory_heap_set_end(self, lh_null);
    lh_memory_heap_set_total_size(self, 0U);
    lh_memory_heap_set_free_size(self, 0U);
    lh_memory_heap_set_fl_bitmap(self, 0U);

    for (lh_usize_t i = 0U; i < LH_MEMORY_HEAP_FL_COUNT; ++i)
    {
        lh_memory_heap_set_sl_mask(self, i, 0U);
    }

    for (lh_usize_t i = 0U; i < LH_MEMORY_HEAP_BUCKET_COUNT; ++i)
    {
        lh_memory_heap_set_bucket_head(self, i, lh_null);
    }
}

lh_bool_t
lh_memory_heap_try_init(lh_memory_heap_t *self, lh_ptr buffer, lh_usize_t size)
{
    lh_memory_heap_deinit(self);
    lh_return_if(lh_ptr_is_null(buffer) || lh_math_is_zero(size), lh_bool_false);

    const lh_uaddr_t raw_addr = lh_ptr_to_uaddr(buffer);
    lh_return_if(lh_interval_closed_is_add_overflow(
                     raw_addr, lh_math_sub_one(LH_MEMORY_HEAP_BLOCK_ALIGN), 0U, LH_UADDR_T_MAX),
                 lh_bool_false);

    lh_ptr const aligned_begin =
        lh_ptr_align_up(lh_void, buffer, lh_cast_static(lh_uaddr_t, LH_MEMORY_HEAP_BLOCK_ALIGN));
    const lh_usize_t lead = lh_cast_static(lh_usize_t, lh_ptr_udiff(aligned_begin, buffer));
    lh_return_if(lh_math_le(size, lead), lh_bool_false);

    const lh_usize_t usable = lh_cast_static(
        lh_usize_t, lh_addr_align_down(lh_cast_static(lh_uaddr_t, lh_math_sub(size, lead)),
                                       lh_cast_static(lh_uaddr_t, LH_MEMORY_HEAP_BLOCK_ALIGN)));
    lh_return_if(lh_math_lt(usable, LH_MEMORY_HEAP_MIN_BUFFER_SIZE), lh_bool_false);

    const lh_usize_t arena_size = lh_math_sub(usable, LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
    lh_memory_heap_block_t *first = lh_ptr_rcast(lh_memory_heap_block_t, aligned_begin);
    lh_memory_heap_block_set_prev_size(first, 0U);
    lh_memory_heap_block_set_state(first, arena_size, lh_bool_false, lh_bool_false);

    lh_memory_heap_block_t *sentinel = lh_memory_heap_block_get_next_phys(first);
    lh_memory_heap_block_set_prev_size(sentinel, arena_size);
    lh_memory_heap_block_set_state(sentinel, 0U, lh_bool_false, lh_bool_true);

    lh_memory_heap_set_begin(self, aligned_begin);
    lh_memory_heap_set_end(self, lh_ptr_add_by_offset(lh_void, aligned_begin, usable));
    lh_memory_heap_set_total_size(self, arena_size);
    lh_memory_heap_insert_free_block(self, first);
    return lh_bool_true;
}

lh_void
lh_memory_heap_init(lh_memory_heap_t *self, lh_ptr buffer, lh_usize_t size)
{
    lh_runtime_check_ifn(lh_memory_heap_try_init(self, buffer, size),
                         lh_runtime_error_code_invalid_argument);
}

lh_ptr
lh_memory_heap_try_alloc(lh_memory_heap_t *self, lh_usize_t size)
{
    lh_return_ifn(lh_memory_heap_is_initialized(self), lh_null);

    lh_usize_t needed = 0U;
    lh_return_ifn(lh_memory_heap_block_try_align_request(size, &needed), lh_null);

    lh_memory_heap_block_t *block = lh_memory_heap_find_free_block(self, needed);
    lh_return_if(lh_ptr_is_null(block), lh_null);

    lh_memory_heap_remove_free_block(self, block);
    lh_memory_heap_block_t *tail = lh_memory_heap_block_split(block, needed);
    if (lh_ptr_is_set(tail))
    {
        lh_memory_heap_insert_free_block(self, tail);
    }

    return lh_memory_heap_block_get_data(block);
}

lh_ptr
lh_memory_heap_alloc(lh_memory_heap_t *self, lh_usize_t size)
{
    lh_ptr ptr = lh_memory_heap_try_alloc(self, size);
    lh_runtime_check_ifn(ptr, lh_runtime_error_code_memory_not_allocated);
    return ptr;
}

lh_void
lh_memory_heap_dealloc(lh_memory_heap_t *self, lh_ptr ptr)
{
    lh_assert_runtime_ref(self);
    lh_return_if(lh_ptr_is_null(ptr));
    lh_assert_runtime(lh_memory_heap_contains(self, ptr), lh_runtime_error_code_invalid_argument);

    lh_memory_heap_block_t *block = lh_memory_heap_block_from_data(ptr);
    lh_assert_runtime(!lh_memory_heap_block_is_free(block), lh_runtime_error_code_invalid_argument);

    lh_memory_heap_block_t *prev = lh_memory_heap_block_get_prev_phys(block);
    if (lh_ptr_is_set(prev) && lh_memory_heap_block_is_free(prev))
    {
        lh_memory_heap_remove_free_block(self, prev);
        lh_memory_heap_block_merge_next(prev, block);
        block = prev;
    }

    lh_memory_heap_block_t *next = lh_memory_heap_block_get_next_phys(block);
    if (lh_ptr_is_set(next) && lh_memory_heap_block_is_free(next))
    {
        lh_memory_heap_remove_free_block(self, next);
        lh_memory_heap_block_merge_next(block, next);
    }

    lh_memory_heap_insert_free_block(self, block);
}

lh_ptr
lh_memory_heap_try_realloc(lh_memory_heap_t *self, lh_ptr ptr, lh_usize_t new_size)
{
    if (lh_math_is_zero(new_size))
    {
        lh_memory_heap_dealloc(self, ptr);
        return lh_null;
    }

    lh_return_if(lh_ptr_is_null(ptr), lh_memory_heap_try_alloc(self, new_size));
    lh_return_ifn(lh_memory_heap_is_initialized(self), lh_null);
    lh_assert_runtime(lh_memory_heap_contains(self, ptr), lh_runtime_error_code_invalid_argument);

    lh_usize_t needed = 0U;
    lh_return_ifn(lh_memory_heap_block_try_align_request(new_size, &needed), lh_null);

    lh_memory_heap_block_t *block = lh_memory_heap_block_from_data(ptr);
    const lh_usize_t cur_size = lh_memory_heap_block_get_size(block);

    if (lh_math_ge(cur_size, needed))
    {
        lh_memory_heap_block_t *tail = lh_memory_heap_block_split(block, needed);
        if (lh_ptr_is_set(tail))
        {
            lh_memory_heap_block_t *next = lh_memory_heap_block_get_next_phys(tail);
            if (lh_ptr_is_set(next) && lh_memory_heap_block_is_free(next))
            {
                lh_memory_heap_remove_free_block(self, next);
                lh_memory_heap_block_merge_next(tail, next);
            }
            lh_memory_heap_insert_free_block(self, tail);
        }
        return ptr;
    }

    lh_memory_heap_block_t *next = lh_memory_heap_block_get_next_phys(block);
    if (lh_ptr_is_set(next) && lh_memory_heap_block_is_free(next))
    {
        const lh_usize_t combined = lh_math_add(cur_size, lh_memory_heap_block_get_size(next));
        if (lh_math_ge(combined, needed))
        {
            lh_memory_heap_remove_free_block(self, next);
            lh_memory_heap_block_merge_next(block, next);

            lh_memory_heap_block_t *tail = lh_memory_heap_block_split(block, needed);
            if (lh_ptr_is_set(tail))
            {
                lh_memory_heap_insert_free_block(self, tail);
            }
            return ptr;
        }
    }

    lh_ptr const new_ptr = lh_memory_heap_try_alloc(self, new_size);
    lh_return_if(lh_ptr_is_null(new_ptr), lh_null);

    const lh_usize_t copy_size =
        lh_math_min(lh_memory_heap_block_get_payload_size(block), new_size);
    lh_memory_std_copy(new_ptr, ptr, copy_size);
    lh_memory_heap_dealloc(self, ptr);
    return new_ptr;
}

lh_ptr
lh_memory_heap_realloc(lh_memory_heap_t *self, lh_ptr ptr, lh_usize_t new_size)
{
    if (lh_math_is_zero(new_size))
    {
        lh_memory_heap_dealloc(self, ptr);
        return lh_null;
    }

    lh_ptr const resized = lh_memory_heap_try_realloc(self, ptr, new_size);
    lh_runtime_check_ifn(resized, lh_runtime_error_code_memory_not_allocated);
    return resized;
}

lh_ptr
lh_memory_heap_allocator_alloc(lh_self_ptr self, lh_usize_t size)
{
    return lh_memory_heap_try_alloc(lh_ptr_rcast(lh_memory_heap_t, self), size);
}

lh_void
lh_memory_heap_allocator_dealloc(lh_self_ptr self, lh_ptr ptr)
{
    lh_memory_heap_dealloc(lh_ptr_rcast(lh_memory_heap_t, self), ptr);
}

lh_ptr
lh_memory_heap_allocator_realloc(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size,
                                 lh_usize_t new_size)
{
    LH_ATTRIBUTE_UNUSED(old_size);
    return lh_memory_heap_try_realloc(lh_ptr_rcast(lh_memory_heap_t, self), ptr, new_size);
}

lh_void
lh_memory_heap_init_allocator(lh_memory_heap_t *self, lh_memory_allocator_t *allocator)
{
    lh_assert_runtime_ref(self);
    lh_memory_allocator_init(allocator, lh_memory_heap_allocator_alloc,
                             lh_memory_heap_allocator_dealloc);
    lh_memory_allocator_set_realloc_cb(allocator, lh_memory_heap_allocator_realloc);
    lh_memory_allocator_set_context(allocator, self);
}
