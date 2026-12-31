/**
 * @file frame.c
 * @brief Implementation of `lh/core/web/js/vm/frame.h`.
 */

#include <lh/core/web/js/vm/frame.h>

#include <lh/core/assert/runtime.h>

lh_u32_t
lh_web_js_vm_frame_get_return_pc(const lh_web_js_vm_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->return_pc;
}

lh_void
lh_web_js_vm_frame_set_return_pc(lh_web_js_vm_frame_t *self, lh_u32_t return_pc)
{
    lh_assert_runtime_ref(self);
    self->return_pc = return_pc;
}

lh_usize_t
lh_web_js_vm_frame_get_local_base(const lh_web_js_vm_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->local_base;
}

lh_void
lh_web_js_vm_frame_set_local_base(lh_web_js_vm_frame_t *self, lh_usize_t local_base)
{
    lh_assert_runtime_ref(self);
    self->local_base = local_base;
}

lh_usize_t
lh_web_js_vm_frame_get_local_count(const lh_web_js_vm_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->local_count;
}

lh_void
lh_web_js_vm_frame_set_local_count(lh_web_js_vm_frame_t *self, lh_usize_t local_count)
{
    lh_assert_runtime_ref(self);
    self->local_count = local_count;
}

lh_usize_t
lh_web_js_vm_frame_get_closure_idx(const lh_web_js_vm_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return self->closure_idx;
}

lh_void
lh_web_js_vm_frame_set_closure_idx(lh_web_js_vm_frame_t *self, lh_usize_t closure_idx)
{
    lh_assert_runtime_ref(self);
    self->closure_idx = closure_idx;
}

const lh_web_js_value_t *
lh_web_js_vm_frame_get_this(const lh_web_js_vm_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->this_val);
}

lh_web_js_value_t *
lh_web_js_vm_frame_get_this_mut(lh_web_js_vm_frame_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->this_val);
}
