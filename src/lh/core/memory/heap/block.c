#include <lh/core/assert.h>
#include <lh/core/bit/ops.h>
#include <lh/core/math.h>
#include <lh/core/memory/heap/block.h>
#include <lh/core/size/limits.h>
#include <lh/core/util/addr.h>
#include <lh/core/util/interval.h>
#include <lh/core/util/ptr.h>
#include <lh/core/util/return.h>

lh_usize_t
lh_memory_heap_block_get_prev_size(const lh_memory_heap_block_t *self)
{
    lh_assert_runtime_ref(self);
    return self->prev_size;
}

lh_void
lh_memory_heap_block_set_prev_size(lh_memory_heap_block_t *self, lh_usize_t prev_size)
{
    lh_assert_runtime_ref(self);
    self->prev_size = prev_size;
}

lh_usize_t
lh_memory_heap_block_get_meta(const lh_memory_heap_block_t *self)
{
    lh_assert_runtime_ref(self);
    return self->meta;
}

lh_void
lh_memory_heap_block_set_meta(lh_memory_heap_block_t *self, lh_usize_t meta)
{
    lh_assert_runtime_ref(self);
    self->meta = meta;
}

lh_usize_t
lh_memory_heap_block_get_size(const lh_memory_heap_block_t *self)
{
    return lh_bit_and(lh_memory_heap_block_get_meta(self),
                      lh_bit_not(LH_MEMORY_HEAP_BLOCK_FLAG_MASK));
}

lh_bool_t
lh_memory_heap_block_is_free(const lh_memory_heap_block_t *self)
{
    return !lh_bit_disjoint(lh_memory_heap_block_get_meta(self), LH_MEMORY_HEAP_BLOCK_FLAG_FREE);
}

lh_bool_t
lh_memory_heap_block_is_sentinel(const lh_memory_heap_block_t *self)
{
    return !lh_bit_disjoint(lh_memory_heap_block_get_meta(self),
                            LH_MEMORY_HEAP_BLOCK_FLAG_SENTINEL);
}

lh_void
lh_memory_heap_block_set_state(lh_memory_heap_block_t *self, lh_usize_t size, lh_bool_t is_free,
                               lh_bool_t is_sentinel)
{
    lh_usize_t meta = lh_bit_and(size, lh_bit_not(LH_MEMORY_HEAP_BLOCK_FLAG_MASK));
    if (is_free)
    {
        meta = lh_bit_or(meta, LH_MEMORY_HEAP_BLOCK_FLAG_FREE);
    }
    if (is_sentinel)
    {
        meta = lh_bit_or(meta, LH_MEMORY_HEAP_BLOCK_FLAG_SENTINEL);
    }
    lh_memory_heap_block_set_meta(self, meta);
}

lh_ptr
lh_memory_heap_block_get_data(lh_memory_heap_block_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_ptr_add_by_offset(lh_void, self, LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
}

lh_memory_heap_block_t *
lh_memory_heap_block_from_data(lh_ptr data)
{
    lh_assert_runtime_ref(data);
    return lh_ptr_sub_by_offset(lh_memory_heap_block_t, data, LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
}

lh_memory_heap_block_t *
lh_memory_heap_block_get_prev_phys(lh_memory_heap_block_t *self)
{
    const lh_usize_t prev_size = lh_memory_heap_block_get_prev_size(self);
    lh_return_if(lh_math_is_zero(prev_size), lh_null);
    return lh_ptr_sub_by_offset(lh_memory_heap_block_t, self, prev_size);
}

lh_void
lh_memory_heap_block_set_free(lh_memory_heap_block_t *self, lh_bool_t is_free)
{
    lh_memory_heap_block_set_state(self, lh_memory_heap_block_get_size(self), is_free,
                                   lh_memory_heap_block_is_sentinel(self));
}

lh_usize_t
lh_memory_heap_block_get_payload_size(const lh_memory_heap_block_t *self)
{
    return lh_math_sub(lh_memory_heap_block_get_size(self), LH_MEMORY_HEAP_BLOCK_HEADER_SIZE);
}

lh_memory_heap_block_t *
lh_memory_heap_block_get_next_phys(lh_memory_heap_block_t *self)
{
    lh_return_if(lh_memory_heap_block_is_sentinel(self), lh_null);
    return lh_ptr_add_by_offset(lh_memory_heap_block_t, self, lh_memory_heap_block_get_size(self));
}

lh_bool_t
lh_memory_heap_block_try_align_request(lh_usize_t size, lh_usize_t *out_block_size)
{
    lh_assert_runtime_ref(out_block_size);

    const lh_usize_t round_pad = lh_math_sub_one(LH_MEMORY_HEAP_BLOCK_ALIGN);
    const lh_usize_t total_pad = lh_math_add(LH_MEMORY_HEAP_BLOCK_HEADER_SIZE, round_pad);
    lh_return_if(lh_interval_closed_is_add_overflow(size, total_pad, 0U, LH_USIZE_T_MAX),
                 lh_bool_false);

    const lh_usize_t aligned = lh_cast_static(
        lh_usize_t,
        lh_addr_align_up(
            lh_cast_static(lh_uaddr_t, lh_math_add(size, LH_MEMORY_HEAP_BLOCK_HEADER_SIZE)),
            lh_cast_static(lh_uaddr_t, LH_MEMORY_HEAP_BLOCK_ALIGN)));
    lh_ptr_deref(out_block_size) = lh_math_max(aligned, LH_MEMORY_HEAP_BLOCK_MIN_SIZE);
    return lh_bool_true;
}

lh_memory_heap_block_t *
lh_memory_heap_block_split(lh_memory_heap_block_t *self, lh_usize_t needed_size)
{
    const lh_usize_t total_size = lh_memory_heap_block_get_size(self);
    lh_return_if(lh_math_lt(total_size, needed_size), lh_null);

    const lh_usize_t rem = lh_math_sub(total_size, needed_size);
    lh_return_if(lh_math_lt(rem, LH_MEMORY_HEAP_BLOCK_MIN_SIZE), lh_null);

    lh_memory_heap_block_set_state(self, needed_size, lh_bool_false, lh_bool_false);

    lh_memory_heap_block_t *tail = lh_memory_heap_block_get_next_phys(self);
    lh_memory_heap_block_set_prev_size(tail, needed_size);
    lh_memory_heap_block_set_state(tail, rem, lh_bool_false, lh_bool_false);

    lh_memory_heap_block_t *after = lh_memory_heap_block_get_next_phys(tail);
    if (lh_ptr_is_set(after))
    {
        lh_memory_heap_block_set_prev_size(after, rem);
    }

    return tail;
}

lh_void
lh_memory_heap_block_merge_next(lh_memory_heap_block_t *self, lh_memory_heap_block_t *next)
{
    const lh_usize_t merged =
        lh_math_add(lh_memory_heap_block_get_size(self), lh_memory_heap_block_get_size(next));
    lh_memory_heap_block_set_state(self, merged, lh_bool_false, lh_bool_false);

    lh_memory_heap_block_t *after = lh_memory_heap_block_get_next_phys(self);
    if (lh_ptr_is_set(after))
    {
        lh_memory_heap_block_set_prev_size(after, merged);
    }
}
