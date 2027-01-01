#include <lh/test/alloc/meter.h>

#include <stdlib.h>

#include <lh/core/runtime/allocator.h>
#include <lh/core/size/limits.h>

lh_ptr
lh_test_alloc_meter_take(lh_self_ptr context, lh_usize_t size)
{
    lh_test_alloc_meter_t *self = context;

    if (self->left == 0U)
    {
        return lh_null;
    }
    --self->left;
    ++self->taken;
    return malloc(size);
}

lh_void
lh_test_alloc_meter_return(lh_self_ptr context, lh_ptr block)
{
    lh_test_alloc_meter_t *self = context;

    if (block != lh_null)
    {
        ++self->returned;
        free(block);
    }
}

lh_void
lh_test_alloc_meter_init(lh_test_alloc_meter_t *self)
{
    self->left = LH_USIZE_T_MAX;
    self->taken = 0U;
    self->returned = 0U;
    lh_memory_allocator_assign(&self->saved, lh_runtime_allocator_get());
    lh_memory_allocator_set(lh_runtime_allocator_get_mut(), lh_test_alloc_meter_take,
                            lh_test_alloc_meter_return);
    lh_memory_allocator_set_context(lh_runtime_allocator_get_mut(), self);
}

lh_void
lh_test_alloc_meter_deinit(lh_test_alloc_meter_t *self)
{
    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &self->saved);
}
