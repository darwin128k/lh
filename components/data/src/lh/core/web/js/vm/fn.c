/**
 * @file fn.c
 * @brief Implementation of `lh/core/web/js/vm/fn.h`.
 */

#include <lh/core/web/js/vm/fn.h>

#include <lh/core/assert/runtime.h>

lh_u32_t
lh_web_js_vm_fn_get_entry(const lh_web_js_vm_fn_t *self)
{
    lh_assert_runtime_ref(self);
    return self->entry;
}

lh_void
lh_web_js_vm_fn_set_entry(lh_web_js_vm_fn_t *self, lh_u32_t entry)
{
    lh_assert_runtime_ref(self);
    self->entry = entry;
}

lh_u16_t
lh_web_js_vm_fn_get_arity(const lh_web_js_vm_fn_t *self)
{
    lh_assert_runtime_ref(self);
    return self->arity;
}

lh_void
lh_web_js_vm_fn_set_arity(lh_web_js_vm_fn_t *self, lh_u16_t arity)
{
    lh_assert_runtime_ref(self);
    self->arity = arity;
}

lh_u16_t
lh_web_js_vm_fn_get_local_count(const lh_web_js_vm_fn_t *self)
{
    lh_assert_runtime_ref(self);
    return self->local_count;
}

lh_void
lh_web_js_vm_fn_set_local_count(lh_web_js_vm_fn_t *self, lh_u16_t local_count)
{
    lh_assert_runtime_ref(self);
    self->local_count = local_count;
}

lh_u16_t
lh_web_js_vm_fn_get_upval_begin(const lh_web_js_vm_fn_t *self)
{
    lh_assert_runtime_ref(self);
    return self->upval_begin;
}

lh_void
lh_web_js_vm_fn_set_upval_begin(lh_web_js_vm_fn_t *self, lh_u16_t upval_begin)
{
    lh_assert_runtime_ref(self);
    self->upval_begin = upval_begin;
}

lh_u16_t
lh_web_js_vm_fn_get_upval_count(const lh_web_js_vm_fn_t *self)
{
    lh_assert_runtime_ref(self);
    return self->upval_count;
}

lh_void
lh_web_js_vm_fn_set_upval_count(lh_web_js_vm_fn_t *self, lh_u16_t upval_count)
{
    lh_assert_runtime_ref(self);
    self->upval_count = upval_count;
}
