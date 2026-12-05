#include <lh/core/memory/typed/allocated.h>
#include <lh/core/numeric/mul.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/math.h>
#include <lh/core/assert.h>
#include <lh/core/util/interval.h>
#include <lh/core/size/limits.h>

lh_void
lh_memory_typed_allocated_clear_by(lh_memory_typed_allocated_t *self,
                                   lh_memory_allocator_t *allocator)
{
    lh_memory_bounds_allocated_clear_by(lh_memory_typed_get_bounds_mut(self), allocator);
}

lh_void
lh_memory_typed_allocated_clear(lh_memory_typed_allocated_t *self)
{
    lh_memory_typed_allocated_clear_by(self, lh_runtime_allocator_get_mut());
}

lh_bool_t
lh_memory_typed_allocated_try_resize_by(lh_memory_typed_allocated_t *self,
                                        lh_memory_allocator_t *allocator, lh_usize_t count)
{
    const lh_usize_t type_size = lh_memory_typed_get_type_size(self);
    if (lh_interval_closed_is_mul_overflow(count, type_size, 0u, LH_USIZE_T_MAX))
    {
        return lh_bool_false;
    }
    return lh_memory_bounds_allocated_try_resize_by(lh_memory_typed_get_bounds_mut(self), allocator,
                                                    lh_numeric_mul_usize(count, type_size));
}

lh_bool_t
lh_memory_typed_allocated_try_resize(lh_memory_typed_allocated_t *self, lh_usize_t count)
{
    return lh_memory_typed_allocated_try_resize_by(self, lh_runtime_allocator_get_mut(), count);
}

lh_void
lh_memory_typed_allocated_exchange_by(lh_memory_typed_allocated_t *self,
                                      lh_memory_allocator_t *allocator,
                                      lh_memory_typed_allocated_t *other)
{
    const lh_usize_t other_type_size = lh_memory_typed_get_type_size(other);
    lh_memory_bounds_allocated_exchange_by(lh_memory_typed_get_bounds_mut(self), allocator,
                                           lh_memory_typed_get_bounds_mut(other));
    lh_memory_typed_set_type_size(self, other_type_size);
}

lh_void
lh_memory_typed_allocated_exchange(lh_memory_typed_allocated_t *self,
                                   lh_memory_typed_allocated_t *other)
{
    lh_memory_typed_allocated_exchange_by(self, lh_runtime_allocator_get_mut(), other);
}

lh_void
lh_memory_typed_allocated_resize_by(lh_memory_typed_allocated_t *self,
                                    lh_memory_allocator_t *allocator, lh_usize_t count)
{
    lh_runtime_check_ifn(lh_memory_typed_allocated_try_resize_by(self, allocator, count),
                         lh_runtime_error_code_memory_not_allocated);
}

lh_void
lh_memory_typed_allocated_resize(lh_memory_typed_allocated_t *self, lh_usize_t count)
{
    lh_memory_typed_allocated_resize_by(self, lh_runtime_allocator_get_mut(), count);
}
