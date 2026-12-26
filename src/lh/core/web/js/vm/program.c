/**
 * @file program.c
 * @brief Implementation of `lh/core/web/js/vm/program.h`.
 */

#include <lh/core/web/js/vm/program.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_array_t *
lh_web_js_vm_program_get_code(const lh_web_js_vm_program_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->code);
}

lh_array_t *
lh_web_js_vm_program_get_code_mut(lh_web_js_vm_program_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->code);
}

const lh_array_t *
lh_web_js_vm_program_get_consts(const lh_web_js_vm_program_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->consts);
}

lh_array_t *
lh_web_js_vm_program_get_consts_mut(lh_web_js_vm_program_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->consts);
}

const lh_array_t *
lh_web_js_vm_program_get_names(const lh_web_js_vm_program_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->names);
}

lh_array_t *
lh_web_js_vm_program_get_names_mut(lh_web_js_vm_program_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->names);
}

const lh_array_t *
lh_web_js_vm_program_get_funcs(const lh_web_js_vm_program_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->funcs);
}

lh_array_t *
lh_web_js_vm_program_get_funcs_mut(lh_web_js_vm_program_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->funcs);
}

const lh_array_t *
lh_web_js_vm_program_get_upvals(const lh_web_js_vm_program_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->upvals);
}

lh_array_t *
lh_web_js_vm_program_get_upvals_mut(lh_web_js_vm_program_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->upvals);
}

lh_void
lh_web_js_vm_program_init(lh_web_js_vm_program_t *self)
{
    lh_array_init(lh_web_js_vm_program_get_code_mut(self), sizeof(lh_byte_t));
    lh_array_init(lh_web_js_vm_program_get_consts_mut(self), sizeof(lh_web_js_value_t));
    lh_array_init(lh_web_js_vm_program_get_names_mut(self), sizeof(lh_str_t));
    lh_array_init(lh_web_js_vm_program_get_funcs_mut(self), sizeof(lh_web_js_vm_fn_t));
    lh_array_init(lh_web_js_vm_program_get_upvals_mut(self), sizeof(lh_web_js_vm_upvalue_desc_t));
}

lh_void
lh_web_js_vm_program_deinit(lh_web_js_vm_program_t *self)
{
    lh_array_t *consts = lh_web_js_vm_program_get_consts_mut(self);
    lh_web_js_value_t *c_data = lh_cast_static(lh_web_js_value_t *, lh_array_get_data(consts));
    const lh_usize_t c_count = lh_array_get_size(consts);
    for (lh_usize_t i = 0U; i < c_count; ++i)
    {
        lh_web_js_value_deinit(lh_addr_of(c_data[i]));
    }
    lh_array_deinit(consts);

    lh_array_t *names = lh_web_js_vm_program_get_names_mut(self);
    lh_str_t *n_data = lh_cast_static(lh_str_t *, lh_array_get_data(names));
    const lh_usize_t n_count = lh_array_get_size(names);
    for (lh_usize_t i = 0U; i < n_count; ++i)
    {
        lh_str_deinit(lh_addr_of(n_data[i]));
    }
    lh_array_deinit(names);

    lh_array_deinit(lh_web_js_vm_program_get_funcs_mut(self));
    lh_array_deinit(lh_web_js_vm_program_get_upvals_mut(self));
    lh_array_deinit(lh_web_js_vm_program_get_code_mut(self));
}

lh_usize_t
lh_web_js_vm_program_get_code_size(const lh_web_js_vm_program_t *self)
{
    return lh_array_get_size(lh_web_js_vm_program_get_code(self));
}

const lh_byte_t *
lh_web_js_vm_program_get_code_data(const lh_web_js_vm_program_t *self)
{
    return lh_cast_static(const lh_byte_t *, lh_array_get_data(lh_web_js_vm_program_get_code(self)));
}

lh_usize_t
lh_web_js_vm_program_get_const_count(const lh_web_js_vm_program_t *self)
{
    return lh_array_get_size(lh_web_js_vm_program_get_consts(self));
}

const lh_web_js_value_t *
lh_web_js_vm_program_get_const(const lh_web_js_vm_program_t *self, lh_u16_t index)
{
    const lh_array_t *consts = lh_web_js_vm_program_get_consts(self);
    lh_return_if(index >= lh_array_get_size(consts), lh_null);
    return lh_cast_static(const lh_web_js_value_t *, lh_array_get_ptr(consts, index));
}

lh_usize_t
lh_web_js_vm_program_get_var_count(const lh_web_js_vm_program_t *self)
{
    return lh_array_get_size(lh_web_js_vm_program_get_names(self));
}

const lh_web_js_vm_fn_t *
lh_web_js_vm_program_get_fn(const lh_web_js_vm_program_t *self, lh_u16_t index)
{
    const lh_array_t *funcs = lh_web_js_vm_program_get_funcs(self);
    lh_return_if(index >= lh_array_get_size(funcs), lh_null);
    return lh_cast_static(const lh_web_js_vm_fn_t *, lh_array_get_ptr(funcs, index));
}

lh_void
lh_web_js_vm_program_emit_u8(lh_web_js_vm_program_t *self, lh_u8_t value)
{
    lh_array_push_back(lh_web_js_vm_program_get_code_mut(self), lh_addr_of(value));
}

lh_void
lh_web_js_vm_program_emit_u16(lh_web_js_vm_program_t *self, lh_u16_t value)
{
    lh_web_js_vm_program_emit_u8(self, lh_cast_static(lh_u8_t, value & 0xFFU));
    lh_web_js_vm_program_emit_u8(self, lh_cast_static(lh_u8_t, (value >> 8U) & 0xFFU));
}

lh_void
lh_web_js_vm_program_emit_u32(lh_web_js_vm_program_t *self, lh_u32_t value)
{
    lh_web_js_vm_program_emit_u8(self, lh_cast_static(lh_u8_t, value & 0xFFU));
    lh_web_js_vm_program_emit_u8(self, lh_cast_static(lh_u8_t, (value >> 8U) & 0xFFU));
    lh_web_js_vm_program_emit_u8(self, lh_cast_static(lh_u8_t, (value >> 16U) & 0xFFU));
    lh_web_js_vm_program_emit_u8(self, lh_cast_static(lh_u8_t, (value >> 24U) & 0xFFU));
}

lh_usize_t
lh_web_js_vm_program_emit_jump(lh_web_js_vm_program_t *self, lh_web_js_vm_opcode_t opcode)
{
    lh_web_js_vm_program_emit_u8(self, lh_cast_static(lh_u8_t, opcode));
    const lh_usize_t patch_offset = lh_web_js_vm_program_get_code_size(self);
    lh_web_js_vm_program_emit_u32(self, 0U);
    return patch_offset;
}

lh_void
lh_web_js_vm_program_patch_u32(lh_web_js_vm_program_t *self, lh_usize_t offset, lh_u32_t target)
{
    lh_array_t *code = lh_web_js_vm_program_get_code_mut(self);
    lh_assert_runtime(offset + 4U <= lh_array_get_size(code), lh_runtime_error_code_out_of_range);
    lh_byte_t *bytes = lh_cast_static(lh_byte_t *, lh_array_get_data(code));
    bytes[offset] = lh_cast_static(lh_byte_t, target & 0xFFU);
    bytes[offset + 1U] = lh_cast_static(lh_byte_t, (target >> 8U) & 0xFFU);
    bytes[offset + 2U] = lh_cast_static(lh_byte_t, (target >> 16U) & 0xFFU);
    bytes[offset + 3U] = lh_cast_static(lh_byte_t, (target >> 24U) & 0xFFU);
}

lh_bool_t
lh_web_js_vm_program_try_add_const(lh_web_js_vm_program_t *self, const lh_web_js_value_t *value,
                                   lh_u16_t *out_index)
{
    lh_assert_runtime_ref(value);
    lh_assert_runtime_ref(out_index);
    lh_array_t *consts = lh_web_js_vm_program_get_consts_mut(self);
    const lh_usize_t count = lh_array_get_size(consts);
    lh_return_if(count >= 0xFFFFU, lh_bool_false);

    lh_web_js_value_t copy;
    lh_web_js_value_init(lh_addr_of(copy));
    lh_web_js_value_assign(lh_addr_of(copy), value);
    lh_array_push_back(consts, lh_addr_of(copy));
    *out_index = lh_cast_static(lh_u16_t, count);
    return lh_bool_true;
}

lh_bool_t
lh_web_js_vm_program_try_intern_var(lh_web_js_vm_program_t *self, lh_str_view_t name,
                                    lh_u16_t *out_slot)
{
    lh_assert_runtime_ref(out_slot);
    lh_array_t *names = lh_web_js_vm_program_get_names_mut(self);
    const lh_str_t *data = lh_cast_static(const lh_str_t *, lh_array_get_data(names));
    const lh_usize_t count = lh_array_get_size(names);

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_str_view_t existing;
        lh_str_as_view(lh_addr_of(data[i]), lh_addr_of(existing));
        if (lh_str_view_equals(lh_addr_of(existing), lh_addr_of(name), lh_bool_false))
        {
            *out_slot = lh_cast_static(lh_u16_t, i);
            return lh_bool_true;
        }
    }

    lh_return_if(count >= 0xFFFFU, lh_bool_false);
    lh_str_t owned;
    lh_str_init_by_view(lh_addr_of(owned), name);
    lh_array_push_back(names, lh_addr_of(owned));
    *out_slot = lh_cast_static(lh_u16_t, count);
    return lh_bool_true;
}

lh_bool_t
lh_web_js_vm_program_try_add_fn(lh_web_js_vm_program_t *self, const lh_web_js_vm_fn_t *fn,
                                lh_u16_t *out_index)
{
    lh_assert_runtime_ref(fn);
    lh_assert_runtime_ref(out_index);
    lh_array_t *funcs = lh_web_js_vm_program_get_funcs_mut(self);
    const lh_usize_t count = lh_array_get_size(funcs);
    lh_return_if(count >= 0xFFFFU, lh_bool_false);

    lh_array_push_back(funcs, fn);
    *out_index = lh_cast_static(lh_u16_t, count);
    return lh_bool_true;
}
