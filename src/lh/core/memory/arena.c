/**
 * @file arena.c
 * @brief Fixed-buffer bump allocator.
 */

#include <lh/core/memory/arena.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/memory/std.h>
#include <lh/core/util/return.h>

#define LH_MEMORY_ARENA_ALIGN 8U

lh_usize_t
lh_memory_arena_align_up(lh_usize_t size)
{
    const lh_usize_t mask = LH_MEMORY_ARENA_ALIGN - 1U;
    if (lh_math_eq(size, 0U))
    {
        return LH_MEMORY_ARENA_ALIGN;
    }
    if (lh_math_gt(size, lh_bit_not(lh_cast_static(lh_usize_t, 0U)) - mask))
    {
        return 0U;
    }
    return lh_bit_and(size + mask, lh_bit_not(mask));
}

lh_byte_t *
lh_memory_arena_get_buffer(const lh_memory_arena_t *self)
{
    lh_assert_runtime_ref(self);
    return self->buffer;
}

lh_void
lh_memory_arena_set_buffer(lh_memory_arena_t *self, lh_byte_t *buffer)
{
    lh_assert_runtime_ref(self);
    self->buffer = buffer;
}

lh_usize_t
lh_memory_arena_get_capacity(const lh_memory_arena_t *self)
{
    lh_assert_runtime_ref(self);
    return self->capacity;
}

lh_void
lh_memory_arena_set_capacity(lh_memory_arena_t *self, lh_usize_t capacity)
{
    lh_assert_runtime_ref(self);
    self->capacity = capacity;
}

lh_usize_t
lh_memory_arena_get_offset(const lh_memory_arena_t *self)
{
    lh_assert_runtime_ref(self);
    return self->offset;
}

lh_void
lh_memory_arena_set_offset(lh_memory_arena_t *self, lh_usize_t offset)
{
    lh_assert_runtime_ref(self);
    self->offset = offset;
}

lh_ptr
lh_memory_arena_get_last_ptr(const lh_memory_arena_t *self)
{
    lh_assert_runtime_ref(self);
    return self->last_ptr;
}

lh_void
lh_memory_arena_set_last_ptr(lh_memory_arena_t *self, lh_ptr last_ptr)
{
    lh_assert_runtime_ref(self);
    self->last_ptr = last_ptr;
}

lh_usize_t
lh_memory_arena_get_last_size(const lh_memory_arena_t *self)
{
    lh_assert_runtime_ref(self);
    return self->last_size;
}

lh_void
lh_memory_arena_set_last_size(lh_memory_arena_t *self, lh_usize_t last_size)
{
    lh_assert_runtime_ref(self);
    self->last_size = last_size;
}

lh_usize_t
lh_memory_arena_get_free_size(const lh_memory_arena_t *self)
{
    return lh_memory_arena_get_capacity(self) - lh_memory_arena_get_offset(self);
}

lh_void
lh_memory_arena_init(lh_memory_arena_t *self, lh_ptr buffer, lh_usize_t capacity)
{
    lh_memory_arena_set_buffer(self, lh_cast_static(lh_byte_t *, buffer));
    lh_memory_arena_set_capacity(self, capacity);
    lh_memory_arena_reset(self);
}

lh_void
lh_memory_arena_reset(lh_memory_arena_t *self)
{
    lh_memory_arena_set_offset(self, 0U);
    lh_memory_arena_set_last_ptr(self, lh_null);
    lh_memory_arena_set_last_size(self, 0U);
}

lh_ptr
lh_memory_arena_try_alloc(lh_memory_arena_t *self, lh_usize_t size)
{
    const lh_usize_t aligned = lh_memory_arena_align_up(size);
    lh_return_if(lh_math_eq(aligned, 0U), lh_null);
    const lh_usize_t offset = lh_memory_arena_get_offset(self);
    lh_return_if(lh_math_gt(aligned, lh_memory_arena_get_free_size(self)), lh_null);

    lh_ptr out = lh_ptr_add_by_offset(lh_byte_t, lh_memory_arena_get_buffer(self), offset);
    lh_memory_arena_set_offset(self, offset + aligned);
    lh_memory_arena_set_last_ptr(self, out);
    lh_memory_arena_set_last_size(self, aligned);
    return out;
}

lh_ptr
lh_memory_arena_try_realloc(lh_memory_arena_t *self, lh_ptr ptr, lh_usize_t old_size,
                            lh_usize_t new_size)
{
    if (lh_null_eq(ptr))
    {
        return lh_memory_arena_try_alloc(self, new_size);
    }

    const lh_usize_t aligned = lh_memory_arena_align_up(new_size);
    lh_return_if(lh_math_eq(aligned, 0U), lh_null);

    if (lh_ptr_eq(ptr, lh_memory_arena_get_last_ptr(self)))
    {
        const lh_usize_t last_size = lh_memory_arena_get_last_size(self);
        const lh_usize_t offset = lh_memory_arena_get_offset(self);
        const lh_usize_t base_offset = offset - last_size;
        lh_return_if(lh_math_gt(aligned, lh_memory_arena_get_capacity(self) - base_offset),
                     lh_null);
        lh_memory_arena_set_offset(self, base_offset + aligned);
        lh_memory_arena_set_last_size(self, aligned);
        return ptr;
    }

    lh_ptr out = lh_memory_arena_try_alloc(self, new_size);
    lh_return_if(lh_null_eq(out), lh_null);
    const lh_usize_t copy_size = lh_math_min(old_size, new_size);
    if (lh_math_gt(copy_size, 0U))
    {
        lh_memory_std_copy(out, ptr, copy_size);
    }
    return out;
}

lh_void
lh_memory_arena_dealloc(lh_memory_arena_t *self, lh_ptr ptr)
{
    if (lh_null_ne(ptr) && lh_ptr_eq(ptr, lh_memory_arena_get_last_ptr(self)))
    {
        lh_memory_arena_set_offset(self, lh_memory_arena_get_offset(self) -
                                             lh_memory_arena_get_last_size(self));
        lh_memory_arena_set_last_ptr(self, lh_null);
        lh_memory_arena_set_last_size(self, 0U);
    }
}

lh_ptr
lh_memory_arena_allocator_alloc_cb(lh_self_ptr self, lh_usize_t size)
{
    return lh_memory_arena_try_alloc(lh_ptr_rcast(lh_memory_arena_t, self), size);
}

lh_void
lh_memory_arena_allocator_dealloc_cb(lh_self_ptr self, lh_ptr ptr)
{
    lh_memory_arena_dealloc(lh_ptr_rcast(lh_memory_arena_t, self), ptr);
}

lh_ptr
lh_memory_arena_allocator_realloc_cb(lh_self_ptr self, lh_ptr ptr, lh_usize_t old_size,
                                     lh_usize_t new_size)
{
    return lh_memory_arena_try_realloc(lh_ptr_rcast(lh_memory_arena_t, self), ptr, old_size,
                                       new_size);
}

lh_void
lh_memory_arena_init_allocator(lh_memory_arena_t *self, lh_memory_allocator_t *allocator)
{
    lh_assert_runtime_ref(self);
    lh_memory_allocator_init(allocator, lh_memory_arena_allocator_alloc_cb,
                             lh_memory_arena_allocator_dealloc_cb);
    lh_memory_allocator_set_realloc_cb(allocator, lh_memory_arena_allocator_realloc_cb);
    lh_memory_allocator_set_context(allocator, self);
}
