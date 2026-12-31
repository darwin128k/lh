/**
 * @file compiler.c
 * @brief Implementation of `lh/core/web/js/vm/compiler.h`.
 */

#include <lh/core/web/js/vm/compiler.h>

#include <lh/core/str/parse/real.h>
#include <lh/core/util/return.h>

lh_web_js_op_t
lh_web_js_vm_compound_assign_base_op(lh_web_js_op_t op)
{
    switch (op)
    {
    case lh_web_js_op_add_assign:
        return lh_web_js_op_add;
    case lh_web_js_op_sub_assign:
        return lh_web_js_op_sub;
    case lh_web_js_op_mul_assign:
        return lh_web_js_op_mul;
    case lh_web_js_op_div_assign:
        return lh_web_js_op_div;
    case lh_web_js_op_mod_assign:
        return lh_web_js_op_mod;
    case lh_web_js_op_shl_assign:
        return lh_web_js_op_shl;
    case lh_web_js_op_shr_assign:
        return lh_web_js_op_shr;
    case lh_web_js_op_ushr_assign:
        return lh_web_js_op_ushr;
    case lh_web_js_op_bit_and_assign:
        return lh_web_js_op_bit_and;
    case lh_web_js_op_bit_xor_assign:
        return lh_web_js_op_bit_xor;
    case lh_web_js_op_bit_or_assign:
        return lh_web_js_op_bit_or;
    default:
        return lh_web_js_op_none;
    }
}

lh_bool_t
lh_web_js_vm_emit_number(lh_web_js_vm_program_t *program, lh_real_t num)
{
    lh_web_js_value_t v;
    lh_web_js_value_init(lh_addr_of(v));
    lh_web_js_value_make_number(lh_addr_of(v), num);
    lh_u16_t idx = 0U;
    const lh_bool_t ok = lh_web_js_vm_program_try_add_const(program, lh_addr_of(v), lh_addr_of(idx));
    lh_web_js_value_deinit(lh_addr_of(v));
    lh_return_ifn(ok, lh_bool_false);

    lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_push_const);
    lh_web_js_vm_program_emit_u16(program, idx);
    return lh_bool_true;
}

lh_bool_t
lh_web_js_vm_intern_string(lh_web_js_vm_program_t *program, lh_str_view_t str, lh_u16_t *out_idx)
{
    lh_web_js_value_t v;
    lh_web_js_value_init(lh_addr_of(v));
    lh_web_js_value_make_string(lh_addr_of(v), str);
    const lh_bool_t ok = lh_web_js_vm_program_try_add_const(program, lh_addr_of(v), out_idx);
    lh_web_js_value_deinit(lh_addr_of(v));
    return ok;
}

lh_bool_t
lh_web_js_vm_find_local(const lh_array_t *locals, lh_str_view_t name, lh_u16_t *out_slot)
{
    lh_return_if(lh_null_eq(locals), lh_bool_false);
    const lh_str_t *data = lh_cast_static(const lh_str_t *, lh_array_get_data(locals));
    const lh_usize_t count = lh_array_get_size(locals);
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
    return lh_bool_false;
}

lh_bool_t
lh_web_js_vm_intern_local(lh_array_t *locals, lh_str_view_t name, lh_u16_t *out_slot)
{
    if (lh_web_js_vm_find_local(locals, name, out_slot))
    {
        return lh_bool_true;
    }
    const lh_usize_t count = lh_array_get_size(locals);
    lh_return_if(count >= 0xFFFFU, lh_bool_false);
    lh_str_t owned;
    lh_str_init_by_view(lh_addr_of(owned), name);
    lh_array_push_back(locals, lh_addr_of(owned));
    *out_slot = lh_cast_static(lh_u16_t, count);
    return lh_bool_true;
}

lh_bool_t
lh_web_js_vm_resolve_var(lh_web_js_vm_program_t *program, lh_array_t *locals, lh_str_view_t name,
                         lh_bool_t *out_is_local, lh_u16_t *out_slot)
{
    if (lh_web_js_vm_find_local(locals, name, out_slot))
    {
        *out_is_local = lh_bool_true;
        return lh_bool_true;
    }
    *out_is_local = lh_bool_false;
    return lh_web_js_vm_program_try_intern_var(program, name, out_slot);
}

lh_bool_t
lh_web_js_vm_add_upval_desc(lh_web_js_vm_scope_t *scope, lh_bool_t is_local, lh_u16_t index,
                            lh_u16_t *out_slot)
{
    const lh_web_js_vm_upvalue_desc_t *data = lh_cast_static(
        const lh_web_js_vm_upvalue_desc_t *, lh_array_get_data(lh_addr_of(scope->upvals)));
    const lh_usize_t count = lh_array_get_size(lh_addr_of(scope->upvals));
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        if (data[i].is_local == is_local && data[i].index == index)
        {
            *out_slot = lh_cast_static(lh_u16_t, i);
            return lh_bool_true;
        }
    }
    lh_return_if(count >= 0xFFFFU, lh_bool_false);
    lh_web_js_vm_upvalue_desc_t desc;
    desc.is_local = is_local;
    desc.index = index;
    lh_array_push_back(lh_addr_of(scope->upvals), lh_addr_of(desc));
    *out_slot = lh_cast_static(lh_u16_t, count);
    return lh_bool_true;
}

lh_bool_t
lh_web_js_vm_resolve_upvalue(lh_web_js_vm_scope_t *scope, lh_str_view_t name, lh_u16_t *out_slot)
{
    lh_return_if(lh_null_eq(scope) || lh_null_eq(scope->outer), lh_bool_false);
    lh_u16_t slot = 0U;
    if (lh_web_js_vm_find_local(lh_addr_of(scope->outer->locals), name, lh_addr_of(slot)))
    {
        return lh_web_js_vm_add_upval_desc(scope, lh_bool_true, slot, out_slot);
    }
    if (lh_web_js_vm_resolve_upvalue(scope->outer, name, lh_addr_of(slot)))
    {
        return lh_web_js_vm_add_upval_desc(scope, lh_bool_false, slot, out_slot);
    }
    return lh_bool_false;
}

lh_bool_t
lh_web_js_vm_resolve_scope(lh_web_js_vm_program_t *program, lh_web_js_vm_scope_t *scope,
                           lh_str_view_t name, lh_u8_t *out_kind, lh_u16_t *out_slot)
{
    if (lh_null_ne(scope))
    {
        if (lh_web_js_vm_find_local(lh_addr_of(scope->locals), name, out_slot))
        {
            *out_kind = 1U;
            return lh_bool_true;
        }
        if (lh_web_js_vm_resolve_upvalue(scope, name, out_slot))
        {
            *out_kind = 2U;
            return lh_bool_true;
        }
    }
    *out_kind = 0U;
    return lh_web_js_vm_program_try_intern_var(program, name, out_slot);
}

lh_web_js_vm_opcode_t
lh_web_js_vm_load_opcode(lh_u8_t kind)
{
    if (kind == 1U)
    {
        return lh_web_js_vm_opcode_load_local;
    }
    return kind == 2U ? lh_web_js_vm_opcode_load_upvalue : lh_web_js_vm_opcode_load_var;
}

lh_web_js_vm_opcode_t
lh_web_js_vm_store_opcode(lh_u8_t kind)
{
    if (kind == 1U)
    {
        return lh_web_js_vm_opcode_store_local;
    }
    return kind == 2U ? lh_web_js_vm_opcode_store_upvalue : lh_web_js_vm_opcode_store_var;
}

lh_bool_t
lh_web_js_vm_compile_function_scope(lh_web_js_vm_program_t *program,
                                    lh_web_js_vm_scope_t *outer_scope, const lh_web_js_node_t *node,
                                    lh_u16_t *out_fn_idx)
{
    const lh_usize_t total_children = lh_web_js_node_get_size(node);
    lh_return_if(total_children == 0U, lh_bool_false);

    const lh_usize_t skip_jump =
        lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);
    const lh_u32_t entry = lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));

    lh_web_js_vm_scope_t fn_scope;
    fn_scope.outer = outer_scope;
    lh_array_init(lh_addr_of(fn_scope.locals), sizeof(lh_str_t));
    lh_array_init(lh_addr_of(fn_scope.upvals), sizeof(lh_web_js_vm_upvalue_desc_t));

    lh_u16_t arity = 0U;
    const lh_web_js_node_t *child = lh_web_js_node_get_first(node);
    const lh_web_js_node_t *body = lh_null;
    lh_bool_t ok = lh_bool_true;
    while (lh_null_ne(child))
    {
        const lh_web_js_node_t *next = lh_web_js_node_get_next(node, child);
        if (lh_null_eq(next))
        {
            body = child;
            break;
        }
        lh_u16_t slot = 0U;
        if (!lh_web_js_vm_intern_local(lh_addr_of(fn_scope.locals),
                                       lh_web_js_node_get_name_view(child), lh_addr_of(slot)))
        {
            ok = lh_bool_false;
            break;
        }
        ++arity;
        child = next;
    }

    if (ok && lh_null_ne(body))
    {
        ok = lh_web_js_vm_compile_stmt_scope(program, lh_addr_of(fn_scope), lh_null, lh_null, body,
                                             lh_bool_false);
    }

    if (ok)
    {
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_push_undefined);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_return);
        lh_web_js_vm_program_patch_u32(
            program, skip_jump,
            lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));

        lh_array_t *prog_upvals = lh_web_js_vm_program_get_upvals_mut(program);
        const lh_usize_t u_begin = lh_array_get_size(prog_upvals);
        const lh_usize_t u_count = lh_array_get_size(lh_addr_of(fn_scope.upvals));
        const lh_web_js_vm_upvalue_desc_t *u_data = lh_cast_static(
            const lh_web_js_vm_upvalue_desc_t *, lh_array_get_data(lh_addr_of(fn_scope.upvals)));
        for (lh_usize_t i = 0U; i < u_count; ++i)
        {
            lh_array_push_back(prog_upvals, lh_addr_of(u_data[i]));
        }

        lh_web_js_vm_fn_t fn;
        lh_web_js_vm_fn_set_entry(lh_addr_of(fn), entry);
        lh_web_js_vm_fn_set_arity(lh_addr_of(fn), arity);
        lh_web_js_vm_fn_set_local_count(
            lh_addr_of(fn), lh_cast_static(lh_u16_t, lh_array_get_size(lh_addr_of(fn_scope.locals))));
        lh_web_js_vm_fn_set_upval_begin(lh_addr_of(fn), lh_cast_static(lh_u16_t, u_begin));
        lh_web_js_vm_fn_set_upval_count(lh_addr_of(fn), lh_cast_static(lh_u16_t, u_count));
        ok = lh_web_js_vm_program_try_add_fn(program, lh_addr_of(fn), out_fn_idx);
    }

    lh_str_t *l_data = lh_cast_static(lh_str_t *, lh_array_get_data(lh_addr_of(fn_scope.locals)));
    const lh_usize_t l_count = lh_array_get_size(lh_addr_of(fn_scope.locals));
    for (lh_usize_t i = 0U; i < l_count; ++i)
    {
        lh_str_deinit(lh_addr_of(l_data[i]));
    }
    lh_array_deinit(lh_addr_of(fn_scope.locals));
    lh_array_deinit(lh_addr_of(fn_scope.upvals));
    return ok;
}

lh_bool_t
lh_web_js_vm_compile_function(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node,
                              lh_u16_t *out_fn_idx)
{
    return lh_web_js_vm_compile_function_scope(program, lh_null, node, out_fn_idx);
}

lh_bool_t
lh_web_js_vm_compile_expr_scope(lh_web_js_vm_program_t *program, lh_web_js_vm_scope_t *scope,
                                const lh_web_js_node_t *node)
{
    lh_return_if(lh_null_eq(node), lh_bool_false);
    const lh_web_js_kind_t kind = lh_web_js_node_get_kind(node);

    switch (kind)
    {
    case lh_web_js_kind_ident: {
        lh_u8_t var_kind = 0U;
        lh_u16_t slot = 0U;
        lh_return_ifn(lh_web_js_vm_resolve_scope(program, scope,
                                                 lh_web_js_node_get_name_view(node),
                                                 lh_addr_of(var_kind), lh_addr_of(slot)),
                      lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_cast_static(lh_u8_t, lh_web_js_vm_load_opcode(var_kind)));
        lh_web_js_vm_program_emit_u16(program, slot);
        return lh_bool_true;
    }

    case lh_web_js_kind_number: {
        const lh_str_view_t text = lh_web_js_node_get_text_view(node);
        lh_real_t num = 0.0;
        lh_return_ifn(lh_str_ptr_parse_real(lh_str_view_get_begin(lh_addr_of(text)),
                                            lh_str_view_get_size(lh_addr_of(text)),
                                            lh_addr_of(num)),
                      lh_bool_false);
        return lh_web_js_vm_emit_number(program, num);
    }

    case lh_web_js_kind_string: {
        lh_u16_t idx = 0U;
        lh_return_ifn(lh_web_js_vm_intern_string(program, lh_web_js_node_get_text_view(node),
                                                 lh_addr_of(idx)),
                      lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_push_const);
        lh_web_js_vm_program_emit_u16(program, idx);
        return lh_bool_true;
    }

    case lh_web_js_kind_array: {
        lh_usize_t count = 0U;
        const lh_web_js_node_t *elem = lh_web_js_node_get_first(node);
        while (lh_null_ne(elem))
        {
            lh_return_if(count >= 0xFFFFU, lh_bool_false);
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, elem), lh_bool_false);
            ++count;
            elem = lh_web_js_node_get_next(node, elem);
        }
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_new_array);
        lh_web_js_vm_program_emit_u16(program, lh_cast_static(lh_u16_t, count));
        return lh_bool_true;
    }

    case lh_web_js_kind_object: {
        lh_usize_t count = 0U;
        const lh_web_js_node_t *prop = lh_web_js_node_get_first(node);
        while (lh_null_ne(prop))
        {
            lh_return_if(count >= 0xFFFFU ||
                             !lh_web_js_node_has_kind(prop, lh_web_js_kind_property),
                         lh_bool_false);
            lh_u16_t key_idx = 0U;
            lh_return_ifn(lh_web_js_vm_intern_string(program,
                                                     lh_web_js_node_get_name_view(prop),
                                                     lh_addr_of(key_idx)),
                          lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_push_const);
            lh_web_js_vm_program_emit_u16(program, key_idx);
            lh_return_ifn(
                lh_web_js_vm_compile_expr_scope(program, scope, lh_web_js_node_get_first(prop)),
                lh_bool_false);
            ++count;
            prop = lh_web_js_node_get_next(node, prop);
        }
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_new_object);
        lh_web_js_vm_program_emit_u16(program, lh_cast_static(lh_u16_t, count));
        return lh_bool_true;
    }

    case lh_web_js_kind_member: {
        lh_return_ifn(
            lh_web_js_vm_compile_expr_scope(program, scope, lh_web_js_node_get_first(node)),
            lh_bool_false);
        lh_u16_t key_idx = 0U;
        lh_return_ifn(lh_web_js_vm_intern_string(program, lh_web_js_node_get_name_view(node),
                                                 lh_addr_of(key_idx)),
                      lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_get_prop);
        lh_web_js_vm_program_emit_u16(program, key_idx);
        return lh_bool_true;
    }

    case lh_web_js_kind_index: {
        const lh_web_js_node_t *obj = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *idx = lh_web_js_node_get_next(node, obj);
        lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, obj), lh_bool_false);
        lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, idx), lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_get_index);
        return lh_bool_true;
    }

    case lh_web_js_kind_null:
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_push_null);
        return lh_bool_true;

    case lh_web_js_kind_this:
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_push_this);
        return lh_bool_true;

    case lh_web_js_kind_bool:
        lh_web_js_vm_program_emit_u8(program, lh_web_js_node_get_flag(node)
                                                  ? lh_web_js_vm_opcode_push_true
                                                  : lh_web_js_vm_opcode_push_false);
        return lh_bool_true;

    case lh_web_js_kind_function_expression: {
        lh_u16_t fn_idx = 0U;
        lh_return_ifn(lh_web_js_vm_compile_function_scope(program, scope, node, lh_addr_of(fn_idx)),
                      lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_make_fn);
        lh_web_js_vm_program_emit_u16(program, fn_idx);
        return lh_bool_true;
    }

    case lh_web_js_kind_call: {
        const lh_web_js_node_t *callee = lh_web_js_node_get_first(node);
        lh_return_if(lh_null_eq(callee), lh_bool_false);

        lh_u8_t call_op = lh_web_js_vm_opcode_call;
        lh_u16_t prop_idx = 0U;
        if (lh_web_js_node_has_kind(callee, lh_web_js_kind_member))
        {
            const lh_web_js_node_t *obj = lh_web_js_node_get_first(callee);
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, obj), lh_bool_false);
            lh_return_ifn(lh_web_js_vm_intern_string(program, lh_web_js_node_get_name_view(callee),
                                                     lh_addr_of(prop_idx)),
                          lh_bool_false);
            call_op = lh_web_js_vm_opcode_call_prop;
        }
        else if (lh_web_js_node_has_kind(callee, lh_web_js_kind_index))
        {
            const lh_web_js_node_t *obj = lh_web_js_node_get_first(callee);
            const lh_web_js_node_t *idx = lh_web_js_node_get_next(callee, obj);
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, obj), lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_dup);
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, idx), lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_get_index);
            call_op = lh_web_js_vm_opcode_call_method;
        }
        else
        {
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, callee), lh_bool_false);
        }

        lh_usize_t argc = 0U;
        const lh_web_js_node_t *arg = lh_web_js_node_get_next(node, callee);
        while (lh_null_ne(arg))
        {
            lh_return_if(argc >= 255U, lh_bool_false);
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, arg), lh_bool_false);
            ++argc;
            arg = lh_web_js_node_get_next(node, arg);
        }
        lh_web_js_vm_program_emit_u8(program, call_op);
        if (call_op == lh_web_js_vm_opcode_call_prop)
        {
            lh_web_js_vm_program_emit_u16(program, prop_idx);
        }
        lh_web_js_vm_program_emit_u8(program, lh_cast_static(lh_u8_t, argc));
        return lh_bool_true;
    }

    case lh_web_js_kind_unary:
        lh_return_ifn(
            lh_web_js_vm_compile_expr_scope(program, scope, lh_web_js_node_get_first(node)),
            lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_unary);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_node_get_op(node));
        return lh_bool_true;

    case lh_web_js_kind_update: {
        const lh_web_js_node_t *target = lh_web_js_node_get_first(node);
        lh_return_if(lh_null_eq(target) || !lh_web_js_node_has_kind(target, lh_web_js_kind_ident),
                     lh_bool_false);
        lh_u8_t var_kind = 0U;
        lh_u16_t slot = 0U;
        lh_return_ifn(lh_web_js_vm_resolve_scope(program, scope,
                                                 lh_web_js_node_get_name_view(target),
                                                 lh_addr_of(var_kind), lh_addr_of(slot)),
                      lh_bool_false);
        const lh_web_js_op_t bin_op = lh_web_js_node_get_op(node) == lh_web_js_op_increment
                                          ? lh_web_js_op_add
                                          : lh_web_js_op_sub;
        const lh_bool_t is_prefix = lh_web_js_node_get_flag(node);

        lh_web_js_vm_program_emit_u8(program, lh_cast_static(lh_u8_t, lh_web_js_vm_load_opcode(var_kind)));
        lh_web_js_vm_program_emit_u16(program, slot);
        if (!is_prefix)
        {
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_dup);
        }
        lh_return_ifn(lh_web_js_vm_emit_number(program, 1.0), lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_binary);
        lh_web_js_vm_program_emit_u8(program, bin_op);
        lh_web_js_vm_program_emit_u8(program, lh_cast_static(lh_u8_t, lh_web_js_vm_store_opcode(var_kind)));
        lh_web_js_vm_program_emit_u16(program, slot);
        if (!is_prefix)
        {
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
        }
        return lh_bool_true;
    }

    case lh_web_js_kind_binary: {
        const lh_web_js_node_t *left = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *right = lh_web_js_node_get_next(node, left);
        const lh_web_js_op_t op = lh_web_js_node_get_op(node);

        lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, left), lh_bool_false);
        if (op == lh_web_js_op_and || op == lh_web_js_op_or)
        {
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_dup);
            const lh_usize_t patch = lh_web_js_vm_program_emit_jump(
                program, op == lh_web_js_op_and ? lh_web_js_vm_opcode_jump_if_false
                                                : lh_web_js_vm_opcode_jump_if_true);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, right), lh_bool_false);
            lh_web_js_vm_program_patch_u32(
                program, patch,
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));
            return lh_bool_true;
        }

        lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, right), lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_binary);
        lh_web_js_vm_program_emit_u8(program, op);
        return lh_bool_true;
    }

    case lh_web_js_kind_assign: {
        const lh_web_js_node_t *target = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *value = lh_web_js_node_get_next(node, target);
        lh_return_if(lh_null_eq(target), lh_bool_false);
        const lh_web_js_op_t op = lh_web_js_node_get_op(node);

        if (lh_web_js_node_has_kind(target, lh_web_js_kind_member))
        {
            lh_return_ifn(
                lh_web_js_vm_compile_expr_scope(program, scope, lh_web_js_node_get_first(target)),
                lh_bool_false);
            lh_u16_t key_idx = 0U;
            lh_return_ifn(lh_web_js_vm_intern_string(program,
                                                     lh_web_js_node_get_name_view(target),
                                                     lh_addr_of(key_idx)),
                          lh_bool_false);
            if (op != lh_web_js_op_assign)
            {
                const lh_web_js_op_t base_op = lh_web_js_vm_compound_assign_base_op(op);
                lh_return_if(base_op == lh_web_js_op_none, lh_bool_false);
                lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_dup);
                lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_get_prop);
                lh_web_js_vm_program_emit_u16(program, key_idx);
                lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, value),
                              lh_bool_false);
                lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_binary);
                lh_web_js_vm_program_emit_u8(program, base_op);
            }
            else
            {
                lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, value),
                              lh_bool_false);
            }
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_set_prop);
            lh_web_js_vm_program_emit_u16(program, key_idx);
            return lh_bool_true;
        }

        if (lh_web_js_node_has_kind(target, lh_web_js_kind_index) && op == lh_web_js_op_assign)
        {
            const lh_web_js_node_t *obj = lh_web_js_node_get_first(target);
            const lh_web_js_node_t *idx = lh_web_js_node_get_next(target, obj);
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, obj), lh_bool_false);
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, idx), lh_bool_false);
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, value), lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_set_index);
            return lh_bool_true;
        }

        lh_return_if(!lh_web_js_node_has_kind(target, lh_web_js_kind_ident), lh_bool_false);
        lh_u8_t var_kind = 0U;
        lh_u16_t slot = 0U;
        lh_return_ifn(lh_web_js_vm_resolve_scope(program, scope,
                                                 lh_web_js_node_get_name_view(target),
                                                 lh_addr_of(var_kind), lh_addr_of(slot)),
                      lh_bool_false);

        if (op == lh_web_js_op_assign)
        {
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, value), lh_bool_false);
        }
        else
        {
            const lh_web_js_op_t base = lh_web_js_vm_compound_assign_base_op(op);
            lh_return_if(base == lh_web_js_op_none, lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_cast_static(lh_u8_t, lh_web_js_vm_load_opcode(var_kind)));
            lh_web_js_vm_program_emit_u16(program, slot);
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, value), lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_binary);
            lh_web_js_vm_program_emit_u8(program, base);
        }
        lh_web_js_vm_program_emit_u8(program, lh_cast_static(lh_u8_t, lh_web_js_vm_store_opcode(var_kind)));
        lh_web_js_vm_program_emit_u16(program, slot);
        return lh_bool_true;
    }

    case lh_web_js_kind_conditional: {
        const lh_web_js_node_t *test = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *conseq = lh_web_js_node_get_next(node, test);
        const lh_web_js_node_t *alt = lh_web_js_node_get_next(node, conseq);

        lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, test), lh_bool_false);
        const lh_usize_t to_alt =
            lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump_if_false);
        lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, conseq), lh_bool_false);
        const lh_usize_t to_end = lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);
        lh_web_js_vm_program_patch_u32(
            program, to_alt, lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));
        lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, alt), lh_bool_false);
        lh_web_js_vm_program_patch_u32(
            program, to_end, lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));
        return lh_bool_true;
    }

    case lh_web_js_kind_sequence: {
        const lh_web_js_node_t *child = lh_web_js_node_get_first(node);
        lh_return_if(lh_null_eq(child), lh_bool_false);
        while (lh_null_ne(child))
        {
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, child), lh_bool_false);
            const lh_web_js_node_t *next = lh_web_js_node_get_next(node, child);
            if (lh_null_ne(next))
            {
                lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
            }
            child = next;
        }
        return lh_bool_true;
    }

    default:
        return lh_bool_false;
    }
}

lh_void
lh_web_js_vm_patch_jumps(lh_web_js_vm_program_t *program, const lh_array_t *jumps,
                         lh_u32_t target_pc)
{
    const lh_usize_t *data = lh_cast_static(const lh_usize_t *, lh_array_get_data(jumps));
    const lh_usize_t count = lh_array_get_size(jumps);
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_web_js_vm_program_patch_u32(program, data[i], target_pc);
    }
}

lh_bool_t
lh_web_js_vm_compile_stmt_scope(lh_web_js_vm_program_t *program, lh_web_js_vm_scope_t *scope,
                                lh_array_t *breaks, lh_array_t *continues,
                                const lh_web_js_node_t *node, lh_bool_t keep_value)
{
    lh_return_if(lh_null_eq(node), lh_bool_false);
    const lh_web_js_kind_t kind = lh_web_js_node_get_kind(node);

    switch (kind)
    {
    case lh_web_js_kind_empty:
        return lh_bool_true;

    case lh_web_js_kind_expression:
        lh_return_ifn(
            lh_web_js_vm_compile_expr_scope(program, scope, lh_web_js_node_get_first(node)),
            lh_bool_false);
        if (!keep_value)
        {
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
        }
        return lh_bool_true;

    case lh_web_js_kind_block: {
        const lh_web_js_node_t *stmt = lh_web_js_node_get_first(node);
        while (lh_null_ne(stmt))
        {
            lh_return_ifn(lh_web_js_vm_compile_stmt_scope(program, scope, breaks, continues, stmt,
                                                          lh_bool_false),
                          lh_bool_false);
            stmt = lh_web_js_node_get_next(node, stmt);
        }
        return lh_bool_true;
    }

    case lh_web_js_kind_var: {
        const lh_web_js_node_t *decl = lh_web_js_node_get_first(node);
        while (lh_null_ne(decl))
        {
            const lh_str_view_t name = lh_web_js_node_get_name_view(decl);
            const lh_bool_t is_local = lh_null_ne(scope);
            lh_u16_t slot = 0U;
            if (is_local)
            {
                lh_return_ifn(
                    lh_web_js_vm_intern_local(lh_addr_of(scope->locals), name, lh_addr_of(slot)),
                    lh_bool_false);
            }
            else
            {
                lh_return_ifn(
                    lh_web_js_vm_program_try_intern_var(program, name, lh_addr_of(slot)),
                    lh_bool_false);
            }

            const lh_web_js_node_t *init = lh_web_js_node_get_first(decl);
            if (lh_null_ne(init))
            {
                lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, init), lh_bool_false);
                lh_web_js_vm_program_emit_u8(program, is_local ? lh_web_js_vm_opcode_store_local
                                                               : lh_web_js_vm_opcode_store_var);
                lh_web_js_vm_program_emit_u16(program, slot);
                lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
            }
            decl = lh_web_js_node_get_next(node, decl);
        }
        return lh_bool_true;
    }

    case lh_web_js_kind_function_declaration: {
        lh_u16_t fn_idx = 0U;
        lh_return_ifn(lh_web_js_vm_compile_function_scope(program, scope, node, lh_addr_of(fn_idx)),
                      lh_bool_false);
        const lh_str_view_t name = lh_web_js_node_get_name_view(node);
        const lh_bool_t is_local = lh_null_ne(scope);
        lh_u16_t slot = 0U;
        if (is_local)
        {
            lh_return_ifn(
                lh_web_js_vm_intern_local(lh_addr_of(scope->locals), name, lh_addr_of(slot)),
                lh_bool_false);
        }
        else
        {
            lh_return_ifn(lh_web_js_vm_program_try_intern_var(program, name, lh_addr_of(slot)),
                          lh_bool_false);
        }
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_make_fn);
        lh_web_js_vm_program_emit_u16(program, fn_idx);
        lh_web_js_vm_program_emit_u8(program, is_local ? lh_web_js_vm_opcode_store_local
                                                       : lh_web_js_vm_opcode_store_var);
        lh_web_js_vm_program_emit_u16(program, slot);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
        return lh_bool_true;
    }

    case lh_web_js_kind_if: {
        const lh_web_js_node_t *test = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *conseq = lh_web_js_node_get_next(node, test);
        const lh_web_js_node_t *alt = lh_web_js_node_get_next(node, conseq);

        lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, test), lh_bool_false);
        const lh_usize_t to_alt =
            lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump_if_false);
        lh_return_ifn(
            lh_web_js_vm_compile_stmt_scope(program, scope, breaks, continues, conseq, lh_bool_false),
            lh_bool_false);
        if (lh_null_ne(alt))
        {
            const lh_usize_t to_end =
                lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);
            lh_web_js_vm_program_patch_u32(
                program, to_alt,
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));
            lh_return_ifn(
                lh_web_js_vm_compile_stmt_scope(program, scope, breaks, continues, alt, lh_bool_false),
                lh_bool_false);
            lh_web_js_vm_program_patch_u32(
                program, to_end,
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));
        }
        else
        {
            lh_web_js_vm_program_patch_u32(
                program, to_alt,
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));
        }
        return lh_bool_true;
    }

    case lh_web_js_kind_for: {
        const lh_web_js_node_t *init = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *test = lh_web_js_node_get_next(node, init);
        const lh_web_js_node_t *update = lh_web_js_node_get_next(node, test);
        const lh_web_js_node_t *body = lh_web_js_node_get_next(node, update);

        if (lh_web_js_node_has_kind(init, lh_web_js_kind_var))
        {
            lh_return_ifn(lh_web_js_vm_compile_stmt_scope(program, scope, breaks, continues, init,
                                                          lh_bool_false),
                          lh_bool_false);
        }
        else if (!lh_web_js_node_has_kind(init, lh_web_js_kind_empty))
        {
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, init), lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
        }

        const lh_u32_t loop_start =
            lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
        lh_usize_t to_end = 0U;
        const lh_bool_t has_test = !lh_web_js_node_has_kind(test, lh_web_js_kind_empty);
        if (has_test)
        {
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, test), lh_bool_false);
            to_end = lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump_if_false);
        }

        lh_array_t loop_breaks;
        lh_array_t loop_continues;
        lh_array_init(lh_addr_of(loop_breaks), sizeof(lh_usize_t));
        lh_array_init(lh_addr_of(loop_continues), sizeof(lh_usize_t));
        const lh_bool_t body_ok = lh_web_js_vm_compile_stmt_scope(
            program, scope, lh_addr_of(loop_breaks), lh_addr_of(loop_continues), body,
            lh_bool_false);
        if (!body_ok)
        {
            lh_array_deinit(lh_addr_of(loop_breaks));
            lh_array_deinit(lh_addr_of(loop_continues));
            return lh_bool_false;
        }

        const lh_u32_t cont_pc =
            lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
        lh_web_js_vm_patch_jumps(program, lh_addr_of(loop_continues), cont_pc);
        lh_array_deinit(lh_addr_of(loop_continues));

        if (!lh_web_js_node_has_kind(update, lh_web_js_kind_empty))
        {
            if (!lh_web_js_vm_compile_expr_scope(program, scope, update))
            {
                lh_array_deinit(lh_addr_of(loop_breaks));
                return lh_bool_false;
            }
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
        }

        const lh_usize_t back = lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);
        lh_web_js_vm_program_patch_u32(program, back, loop_start);

        const lh_u32_t end_pc =
            lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
        if (has_test)
        {
            lh_web_js_vm_program_patch_u32(program, to_end, end_pc);
        }
        lh_web_js_vm_patch_jumps(program, lh_addr_of(loop_breaks), end_pc);
        lh_array_deinit(lh_addr_of(loop_breaks));
        return lh_bool_true;
    }

    case lh_web_js_kind_while: {
        const lh_web_js_node_t *test = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *body = lh_null_ne(test) ? lh_web_js_node_get_next(node, test) : lh_null;
        lh_return_if(lh_null_eq(test) || lh_null_eq(body), lh_bool_false);

        const lh_u32_t loop_start =
            lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
        lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, test), lh_bool_false);
        const lh_usize_t to_end =
            lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump_if_false);

        lh_array_t loop_breaks;
        lh_array_t loop_continues;
        lh_array_init(lh_addr_of(loop_breaks), sizeof(lh_usize_t));
        lh_array_init(lh_addr_of(loop_continues), sizeof(lh_usize_t));
        const lh_bool_t body_ok = lh_web_js_vm_compile_stmt_scope(
            program, scope, lh_addr_of(loop_breaks), lh_addr_of(loop_continues), body,
            lh_bool_false);
        if (!body_ok)
        {
            lh_array_deinit(lh_addr_of(loop_breaks));
            lh_array_deinit(lh_addr_of(loop_continues));
            return lh_bool_false;
        }

        const lh_usize_t back = lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);
        lh_web_js_vm_program_patch_u32(program, back, loop_start);
        lh_web_js_vm_patch_jumps(program, lh_addr_of(loop_continues), loop_start);
        lh_array_deinit(lh_addr_of(loop_continues));

        const lh_u32_t end_pc =
            lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
        lh_web_js_vm_program_patch_u32(program, to_end, end_pc);
        lh_web_js_vm_patch_jumps(program, lh_addr_of(loop_breaks), end_pc);
        lh_array_deinit(lh_addr_of(loop_breaks));
        return lh_bool_true;
    }

    case lh_web_js_kind_do_while: {
        const lh_web_js_node_t *body = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *test = lh_null_ne(body) ? lh_web_js_node_get_next(node, body) : lh_null;
        lh_return_if(lh_null_eq(body) || lh_null_eq(test), lh_bool_false);

        const lh_u32_t body_start =
            lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));

        lh_array_t loop_breaks;
        lh_array_t loop_continues;
        lh_array_init(lh_addr_of(loop_breaks), sizeof(lh_usize_t));
        lh_array_init(lh_addr_of(loop_continues), sizeof(lh_usize_t));
        const lh_bool_t body_ok = lh_web_js_vm_compile_stmt_scope(
            program, scope, lh_addr_of(loop_breaks), lh_addr_of(loop_continues), body,
            lh_bool_false);
        if (!body_ok)
        {
            lh_array_deinit(lh_addr_of(loop_breaks));
            lh_array_deinit(lh_addr_of(loop_continues));
            return lh_bool_false;
        }

        const lh_u32_t test_pc =
            lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
        lh_web_js_vm_patch_jumps(program, lh_addr_of(loop_continues), test_pc);
        lh_array_deinit(lh_addr_of(loop_continues));

        if (!lh_web_js_vm_compile_expr_scope(program, scope, test))
        {
            lh_array_deinit(lh_addr_of(loop_breaks));
            return lh_bool_false;
        }
        const lh_usize_t back =
            lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump_if_true);
        lh_web_js_vm_program_patch_u32(program, back, body_start);

        const lh_u32_t end_pc =
            lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
        lh_web_js_vm_patch_jumps(program, lh_addr_of(loop_breaks), end_pc);
        lh_array_deinit(lh_addr_of(loop_breaks));
        return lh_bool_true;
    }

    case lh_web_js_kind_break: {
        lh_return_if(lh_null_eq(breaks), lh_bool_false);
        const lh_usize_t patch = lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);
        lh_array_push_back(breaks, lh_addr_of(patch));
        return lh_bool_true;
    }

    case lh_web_js_kind_continue: {
        lh_return_if(lh_null_eq(continues), lh_bool_false);
        const lh_usize_t patch = lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);
        lh_array_push_back(continues, lh_addr_of(patch));
        return lh_bool_true;
    }

    case lh_web_js_kind_switch: {
        const lh_web_js_node_t *disc = lh_web_js_node_get_first(node);
        lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, disc), lh_bool_false);

        lh_array_t sw_breaks;
        lh_array_t case_jumps;
        lh_array_init(lh_addr_of(sw_breaks), sizeof(lh_usize_t));
        lh_array_init(lh_addr_of(case_jumps), sizeof(lh_usize_t));

        lh_usize_t default_patch = 0U;
        lh_bool_t has_default = lh_bool_false;
        lh_bool_t ok = lh_bool_true;

        const lh_web_js_node_t *clause = lh_web_js_node_get_next(node, disc);
        while (lh_null_ne(clause) && ok)
        {
            if (lh_web_js_node_has_kind(clause, lh_web_js_kind_case))
            {
                lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_dup);
                ok = lh_web_js_vm_compile_expr_scope(program, scope,
                                                     lh_web_js_node_get_first(clause));
                if (ok)
                {
                    lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_binary);
                    lh_web_js_vm_program_emit_u8(program, lh_web_js_op_strict_eq);
                    const lh_usize_t jmp =
                        lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump_if_true);
                    lh_array_push_back(lh_addr_of(case_jumps), lh_addr_of(jmp));
                }
            }
            else if (lh_web_js_node_has_kind(clause, lh_web_js_kind_default))
            {
                has_default = lh_bool_true;
            }
            else
            {
                ok = lh_bool_false;
            }
            clause = lh_web_js_node_get_next(node, clause);
        }

        lh_usize_t skip_all = 0U;
        if (ok)
        {
            skip_all = lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);
            if (has_default)
            {
                default_patch = skip_all;
            }
        }

        lh_usize_t case_idx = 0U;
        const lh_usize_t *cj_data =
            lh_cast_static(const lh_usize_t *, lh_array_get_data(lh_addr_of(case_jumps)));
        clause = lh_web_js_node_get_next(node, disc);
        while (lh_null_ne(clause) && ok)
        {
            const lh_u32_t body_pc =
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
            const lh_web_js_node_t *stmt = lh_null;
            if (lh_web_js_node_has_kind(clause, lh_web_js_kind_case))
            {
                lh_web_js_vm_program_patch_u32(program, cj_data[case_idx++], body_pc);
                stmt = lh_web_js_node_get_next(clause, lh_web_js_node_get_first(clause));
            }
            else
            {
                lh_web_js_vm_program_patch_u32(program, default_patch, body_pc);
                stmt = lh_web_js_node_get_first(clause);
            }
            while (lh_null_ne(stmt) && ok)
            {
                ok = lh_web_js_vm_compile_stmt_scope(program, scope, lh_addr_of(sw_breaks),
                                                     continues, stmt, lh_bool_false);
                stmt = lh_web_js_node_get_next(clause, stmt);
            }
            clause = lh_web_js_node_get_next(node, clause);
        }

        if (ok)
        {
            const lh_u32_t end_pc =
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
            if (!has_default)
            {
                lh_web_js_vm_program_patch_u32(program, skip_all, end_pc);
            }
            const lh_usize_t *sb_data =
                lh_cast_static(const lh_usize_t *, lh_array_get_data(lh_addr_of(sw_breaks)));
            const lh_usize_t sb_count = lh_array_get_size(lh_addr_of(sw_breaks));
            for (lh_usize_t i = 0U; i < sb_count; ++i)
            {
                lh_web_js_vm_program_patch_u32(program, sb_data[i], end_pc);
            }
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
        }

        lh_array_deinit(lh_addr_of(case_jumps));
        lh_array_deinit(lh_addr_of(sw_breaks));
        return ok;
    }

    case lh_web_js_kind_return: {
        const lh_web_js_node_t *arg = lh_web_js_node_get_first(node);
        if (lh_null_ne(arg))
        {
            lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, arg), lh_bool_false);
        }
        else
        {
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_push_undefined);
        }
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_return);
        return lh_bool_true;
    }

    case lh_web_js_kind_throw: {
        const lh_web_js_node_t *arg = lh_web_js_node_get_first(node);
        lh_return_if(lh_null_eq(arg), lh_bool_false);
        lh_return_ifn(lh_web_js_vm_compile_expr_scope(program, scope, arg), lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_throw);
        return lh_bool_true;
    }

    case lh_web_js_kind_try: {
        const lh_web_js_node_t *try_block = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *second =
            lh_null_ne(try_block) ? lh_web_js_node_get_next(node, try_block) : lh_null;
        lh_return_if(lh_null_eq(try_block) || lh_null_eq(second), lh_bool_false);

        const lh_web_js_node_t *catch_node =
            lh_web_js_node_has_kind(second, lh_web_js_kind_catch) ? second : lh_null;
        const lh_web_js_node_t *finally_block =
            lh_null_ne(catch_node) ? lh_web_js_node_get_next(node, catch_node) : second;

        lh_usize_t patch_finally_err = 0U;
        if (lh_null_ne(finally_block))
        {
            patch_finally_err =
                lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_push_try);
        }

        if (lh_null_ne(catch_node))
        {
            const lh_web_js_node_t *catch_block = lh_web_js_node_get_first(catch_node);
            lh_return_if(lh_null_eq(catch_block), lh_bool_false);

            const lh_usize_t patch_catch =
                lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_push_try);
            lh_return_ifn(lh_web_js_vm_compile_stmt_scope(program, scope, breaks, continues,
                                                          try_block, lh_bool_false),
                          lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop_try);
            const lh_usize_t patch_after_catch =
                lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);

            const lh_u32_t catch_pc =
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
            lh_web_js_vm_program_patch_u32(program, patch_catch, catch_pc);

            const lh_str_view_t catch_name = lh_web_js_node_get_name_view(catch_node);
            lh_u16_t slot = 0U;
            if (lh_null_ne(scope))
            {
                lh_return_ifn(lh_web_js_vm_intern_local(lh_addr_of(scope->locals), catch_name,
                                                        lh_addr_of(slot)),
                              lh_bool_false);
                lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_store_local);
            }
            else
            {
                lh_return_ifn(
                    lh_web_js_vm_program_try_intern_var(program, catch_name, lh_addr_of(slot)),
                    lh_bool_false);
                lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_store_var);
            }
            lh_web_js_vm_program_emit_u16(program, slot);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);

            lh_return_ifn(lh_web_js_vm_compile_stmt_scope(program, scope, breaks, continues,
                                                          catch_block, lh_bool_false),
                          lh_bool_false);

            const lh_u32_t after_catch_pc =
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
            lh_web_js_vm_program_patch_u32(program, patch_after_catch, after_catch_pc);
        }
        else
        {
            lh_return_ifn(lh_web_js_vm_compile_stmt_scope(program, scope, breaks, continues,
                                                          try_block, lh_bool_false),
                          lh_bool_false);
        }

        if (lh_null_ne(finally_block))
        {
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop_try);
            lh_return_ifn(lh_web_js_vm_compile_stmt_scope(program, scope, breaks, continues,
                                                          finally_block, lh_bool_false),
                          lh_bool_false);
            const lh_usize_t patch_end =
                lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);

            const lh_u32_t finally_err_pc =
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
            lh_web_js_vm_program_patch_u32(program, patch_finally_err, finally_err_pc);
            lh_return_ifn(lh_web_js_vm_compile_stmt_scope(program, scope, breaks, continues,
                                                          finally_block, lh_bool_false),
                          lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_throw);

            const lh_u32_t end_pc =
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
            lh_web_js_vm_program_patch_u32(program, patch_end, end_pc);
        }
        return lh_bool_true;
    }

    case lh_web_js_kind_program: {
        const lh_web_js_node_t *stmt = lh_web_js_node_get_first(node);
        while (lh_null_ne(stmt))
        {
            const lh_web_js_node_t *next = lh_web_js_node_get_next(node, stmt);
            const lh_bool_t is_last_expr =
                lh_null_eq(next) && lh_web_js_node_has_kind(stmt, lh_web_js_kind_expression);
            lh_return_ifn(lh_web_js_vm_compile_stmt_scope(program, scope, breaks, continues, stmt,
                                                          is_last_expr),
                          lh_bool_false);
            stmt = next;
        }
        return lh_bool_true;
    }

    default:
        return lh_bool_false;
    }
}

lh_bool_t
lh_web_js_vm_compile_expr_in(lh_web_js_vm_program_t *program, lh_array_t *locals,
                             const lh_web_js_node_t *node)
{
    if (lh_null_eq(locals))
    {
        return lh_web_js_vm_compile_expr_scope(program, lh_null, node);
    }
    lh_web_js_vm_scope_t scope;
    scope.outer = lh_null;
    scope.locals = *locals;
    lh_array_init(lh_addr_of(scope.upvals), sizeof(lh_web_js_vm_upvalue_desc_t));
    const lh_bool_t ok = lh_web_js_vm_compile_expr_scope(program, lh_addr_of(scope), node);
    *locals = scope.locals;
    lh_array_deinit(lh_addr_of(scope.upvals));
    return ok;
}

lh_bool_t
lh_web_js_vm_compile_stmt_in(lh_web_js_vm_program_t *program, lh_array_t *locals,
                             const lh_web_js_node_t *node, lh_bool_t keep_value)
{
    return lh_web_js_vm_compile_stmt_ctx(program, locals, lh_null, node, keep_value);
}

lh_bool_t
lh_web_js_vm_compile_stmt_ctx(lh_web_js_vm_program_t *program, lh_array_t *locals,
                              lh_array_t *breaks, const lh_web_js_node_t *node,
                              lh_bool_t keep_value)
{
    if (lh_null_eq(locals))
    {
        return lh_web_js_vm_compile_stmt_scope(program, lh_null, breaks, lh_null, node, keep_value);
    }
    lh_web_js_vm_scope_t scope;
    scope.outer = lh_null;
    scope.locals = *locals;
    lh_array_init(lh_addr_of(scope.upvals), sizeof(lh_web_js_vm_upvalue_desc_t));
    const lh_bool_t ok = lh_web_js_vm_compile_stmt_scope(program, lh_addr_of(scope), breaks,
                                                         lh_null, node, keep_value);
    *locals = scope.locals;
    lh_array_deinit(lh_addr_of(scope.upvals));
    return ok;
}

lh_bool_t
lh_web_js_vm_compile_expr(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node)
{
    return lh_web_js_vm_compile_expr_scope(program, lh_null, node);
}

lh_bool_t
lh_web_js_vm_compile_stmt(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node,
                          lh_bool_t keep_value)
{
    return lh_web_js_vm_compile_stmt_scope(program, lh_null, lh_null, lh_null, node, keep_value);
}

lh_bool_t
lh_web_js_vm_try_compile(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node)
{
    lh_return_if(lh_null_eq(program) || lh_null_eq(node), lh_bool_false);
    if (lh_web_js_node_has_kind(node, lh_web_js_kind_program) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_block) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_var) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_function_declaration) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_if) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_for) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_while) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_do_while) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_break) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_continue) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_switch) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_return) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_throw) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_try) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_expression) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_empty))
    {
        return lh_web_js_vm_compile_stmt(program, node, lh_bool_true);
    }
    return lh_web_js_vm_compile_expr(program, node);
}
