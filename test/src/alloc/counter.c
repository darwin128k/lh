#include <lh/test/alloc/counter.h>

#include <lh/core/runtime/allocator.h>

#include <stdlib.h>

/** The counter at work; an allocator of the runtime has no better place for it. */
static lh_test_alloc_counter_t *current;

lh_ptr
lh_test_alloc_counter_take(lh_self_ptr self, lh_usize_t size)
{
    (lh_void) self;
    ++current->count;
    return malloc(size);
}

lh_void
lh_test_alloc_counter_give(lh_self_ptr self, lh_ptr ptr)
{
    (lh_void) self;
    free(ptr);
}

lh_void
lh_test_alloc_counter_init(lh_test_alloc_counter_t *self)
{
    self->count = 0u;
    current = self;
    lh_memory_allocator_assign(&self->saved, lh_runtime_allocator_get());
    lh_memory_allocator_set(lh_runtime_allocator_get_mut(), lh_test_alloc_counter_take,
                            lh_test_alloc_counter_give);
}

lh_void
lh_test_alloc_counter_deinit(lh_test_alloc_counter_t *self)
{
    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &self->saved);
    current = lh_null;
}

lh_usize_t
lh_test_alloc_counter_get_count(const lh_test_alloc_counter_t *self)
{
    return self->count;
}
