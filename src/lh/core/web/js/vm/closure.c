/**
 * @file closure.c
 * @brief Implementation of `lh/core/web/js/vm/closure.h`.
 */

#include <lh/core/web/js/vm/closure.h>

#include <lh/core/assert/runtime.h>

lh_void
lh_web_js_vm_closure_init(lh_web_js_vm_closure_t *self, lh_u16_t fn_idx)
{
    lh_assert_runtime_ref(self);
    self->fn_idx = fn_idx;
    lh_array_init(lh_addr_of(self->upvals), sizeof(lh_usize_t));
}

lh_void
lh_web_js_vm_closure_deinit(lh_web_js_vm_closure_t *self)
{
    lh_assert_runtime_ref(self);
    lh_array_deinit(lh_addr_of(self->upvals));
}
