/**
 * @file vm.c
 * @brief Independent bounded bytecode execution.
 */

#include <lh/core/vm.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_byte_t *
lh_vm_get_data(const lh_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return self->data;
}

lh_void
lh_vm_set_data(lh_vm_t *self, const lh_byte_t *data)
{
    lh_assert_runtime_ref(self);
    self->data = data;
}

lh_usize_t
lh_vm_get_size(const lh_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return self->size;
}

lh_void
lh_vm_set_size(lh_vm_t *self, lh_usize_t size)
{
    lh_assert_runtime_ref(self);
    self->size = size;
}

lh_usize_t
lh_vm_get_pc(const lh_vm_t *self)
{
    lh_assert_runtime_ref(self);
    return self->pc;
}

lh_void
lh_vm_set_pc(lh_vm_t *self, lh_usize_t pc)
{
    lh_assert_runtime_ref(self);
    self->pc = pc;
}

lh_void
lh_vm_init(lh_vm_t *self, const lh_byte_t *data, lh_usize_t size)
{
    lh_vm_set_data(self, data);
    lh_vm_set_size(self, size);
    lh_vm_set_pc(self, 0U);
}

lh_bool_t
lh_vm_try_seek(lh_vm_t *self, lh_usize_t pc)
{
    lh_return_if(lh_null_eq(self) || pc > lh_vm_get_size(self), lh_bool_false);
    lh_vm_set_pc(self, pc);
    return lh_bool_true;
}

lh_bool_t
lh_vm_try_get_range(const lh_vm_t *self, lh_usize_t begin, lh_usize_t end, const lh_byte_t **out)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(out) || begin > end, lh_bool_false);
    const lh_usize_t size = lh_vm_get_size(self);
    lh_return_if(end > size, lh_bool_false);
    const lh_byte_t *data = lh_vm_get_data(self);
    lh_return_if(lh_null_eq(data) && size != 0U, lh_bool_false);
    *out = begin == 0U ? data : lh_ptr_add_by_offset(const lh_byte_t, data, begin);
    return lh_bool_true;
}

lh_vm_result_t
lh_vm_run(lh_vm_t *self, lh_usize_t end, lh_vm_step_cb step, lh_ptr context, lh_usize_t budget)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(step), lh_vm_result_fault);
    lh_usize_t pc = lh_vm_get_pc(self);
    const lh_byte_t *data = lh_vm_get_data(self);
    const lh_usize_t size = lh_vm_get_size(self);
    lh_return_if(pc > end || end > size || (size != 0U && lh_null_eq(data)), lh_vm_result_fault);

    lh_vm_result_t result = lh_vm_result_continue;
    while (pc < end && budget != 0U)
    {
        lh_usize_t next = pc;
        result = step(context, lh_ptr_add_by_offset(const lh_byte_t, data, pc), end - pc, &next);
        if (next > end)
        {
            result = lh_vm_result_fault;
            break;
        }
        if (result != lh_vm_result_continue)
        {
            if (result == lh_vm_result_halt || result == lh_vm_result_fault)
            {
                pc = next;
            }
            else
            {
                result = lh_vm_result_fault;
            }
            break;
        }
        pc = next;
        --budget;
    }

    lh_vm_set_pc(self, pc);
    if (result != lh_vm_result_continue)
    {
        return result;
    }
    return pc == end ? lh_vm_result_end : lh_vm_result_budget;
}
