/**
 * @file compiler.c
 * @brief Implementation of `lh/core/web/js/vm/compiler.h`.
 */

#include <lh/core/web/js/vm/compiler.h>

#include <lh/core/str/parse/real.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_web_js_vm_compile_expr(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node);

lh_bool_t
lh_web_js_vm_compile_stmt(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node,
                          lh_bool_t keep_value);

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
lh_web_js_vm_compile_expr(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node)
{
    lh_return_if(lh_null_eq(node), lh_bool_false);
    const lh_web_js_kind_t kind = lh_web_js_node_get_kind(node);

    switch (kind)
    {
    case lh_web_js_kind_ident: {
        lh_u16_t slot = 0U;
        lh_return_ifn(lh_web_js_vm_program_try_intern_var(program,
                                                          lh_web_js_node_get_name_view(node),
                                                          lh_addr_of(slot)),
                      lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_load_var);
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
        lh_web_js_value_t v;
        lh_web_js_value_init(lh_addr_of(v));
        lh_web_js_value_make_string(lh_addr_of(v), lh_web_js_node_get_text_view(node));
        lh_u16_t idx = 0U;
        const lh_bool_t ok =
            lh_web_js_vm_program_try_add_const(program, lh_addr_of(v), lh_addr_of(idx));
        lh_web_js_value_deinit(lh_addr_of(v));
        lh_return_ifn(ok, lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_push_const);
        lh_web_js_vm_program_emit_u16(program, idx);
        return lh_bool_true;
    }

    case lh_web_js_kind_null:
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_push_null);
        return lh_bool_true;

    case lh_web_js_kind_bool:
        lh_web_js_vm_program_emit_u8(program, lh_web_js_node_get_flag(node)
                                                  ? lh_web_js_vm_opcode_push_true
                                                  : lh_web_js_vm_opcode_push_false);
        return lh_bool_true;

    case lh_web_js_kind_unary:
        lh_return_ifn(lh_web_js_vm_compile_expr(program, lh_web_js_node_get_first(node)),
                      lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_unary);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_node_get_op(node));
        return lh_bool_true;

    case lh_web_js_kind_update: {
        const lh_web_js_node_t *target = lh_web_js_node_get_first(node);
        lh_return_if(lh_null_eq(target) || !lh_web_js_node_has_kind(target, lh_web_js_kind_ident),
                     lh_bool_false);
        lh_u16_t slot = 0U;
        lh_return_ifn(lh_web_js_vm_program_try_intern_var(program,
                                                          lh_web_js_node_get_name_view(target),
                                                          lh_addr_of(slot)),
                      lh_bool_false);
        const lh_web_js_op_t bin_op = lh_web_js_node_get_op(node) == lh_web_js_op_increment
                                          ? lh_web_js_op_add
                                          : lh_web_js_op_sub;
        const lh_bool_t is_prefix = lh_web_js_node_get_flag(node);

        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_load_var);
        lh_web_js_vm_program_emit_u16(program, slot);
        if (!is_prefix)
        {
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_dup);
        }
        lh_return_ifn(lh_web_js_vm_emit_number(program, 1.0), lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_binary);
        lh_web_js_vm_program_emit_u8(program, bin_op);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_store_var);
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

        lh_return_ifn(lh_web_js_vm_compile_expr(program, left), lh_bool_false);
        if (op == lh_web_js_op_and || op == lh_web_js_op_or)
        {
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_dup);
            const lh_usize_t patch = lh_web_js_vm_program_emit_jump(
                program, op == lh_web_js_op_and ? lh_web_js_vm_opcode_jump_if_false
                                                : lh_web_js_vm_opcode_jump_if_true);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
            lh_return_ifn(lh_web_js_vm_compile_expr(program, right), lh_bool_false);
            lh_web_js_vm_program_patch_u32(
                program, patch, lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));
            return lh_bool_true;
        }

        lh_return_ifn(lh_web_js_vm_compile_expr(program, right), lh_bool_false);
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_binary);
        lh_web_js_vm_program_emit_u8(program, op);
        return lh_bool_true;
    }

    case lh_web_js_kind_assign: {
        const lh_web_js_node_t *target = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *value = lh_web_js_node_get_next(node, target);
        lh_return_if(lh_null_eq(target) || !lh_web_js_node_has_kind(target, lh_web_js_kind_ident),
                     lh_bool_false);
        lh_u16_t slot = 0U;
        lh_return_ifn(lh_web_js_vm_program_try_intern_var(program,
                                                          lh_web_js_node_get_name_view(target),
                                                          lh_addr_of(slot)),
                      lh_bool_false);

        const lh_web_js_op_t op = lh_web_js_node_get_op(node);
        if (op == lh_web_js_op_assign)
        {
            lh_return_ifn(lh_web_js_vm_compile_expr(program, value), lh_bool_false);
        }
        else
        {
            const lh_web_js_op_t base = lh_web_js_vm_compound_assign_base_op(op);
            lh_return_if(base == lh_web_js_op_none, lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_load_var);
            lh_web_js_vm_program_emit_u16(program, slot);
            lh_return_ifn(lh_web_js_vm_compile_expr(program, value), lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_binary);
            lh_web_js_vm_program_emit_u8(program, base);
        }
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_store_var);
        lh_web_js_vm_program_emit_u16(program, slot);
        return lh_bool_true;
    }

    case lh_web_js_kind_conditional: {
        const lh_web_js_node_t *test = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *conseq = lh_web_js_node_get_next(node, test);
        const lh_web_js_node_t *alt = lh_web_js_node_get_next(node, conseq);

        lh_return_ifn(lh_web_js_vm_compile_expr(program, test), lh_bool_false);
        const lh_usize_t to_alt =
            lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump_if_false);
        lh_return_ifn(lh_web_js_vm_compile_expr(program, conseq), lh_bool_false);
        const lh_usize_t to_end = lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);
        lh_web_js_vm_program_patch_u32(
            program, to_alt, lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));
        lh_return_ifn(lh_web_js_vm_compile_expr(program, alt), lh_bool_false);
        lh_web_js_vm_program_patch_u32(
            program, to_end, lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));
        return lh_bool_true;
    }

    case lh_web_js_kind_sequence: {
        const lh_web_js_node_t *child = lh_web_js_node_get_first(node);
        lh_return_if(lh_null_eq(child), lh_bool_false);
        while (lh_null_ne(child))
        {
            lh_return_ifn(lh_web_js_vm_compile_expr(program, child), lh_bool_false);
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

lh_bool_t
lh_web_js_vm_compile_stmt(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node,
                          lh_bool_t keep_value)
{
    lh_return_if(lh_null_eq(node), lh_bool_false);
    const lh_web_js_kind_t kind = lh_web_js_node_get_kind(node);

    switch (kind)
    {
    case lh_web_js_kind_empty:
        return lh_bool_true;

    case lh_web_js_kind_expression:
        lh_return_ifn(lh_web_js_vm_compile_expr(program, lh_web_js_node_get_first(node)),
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
            lh_return_ifn(lh_web_js_vm_compile_stmt(program, stmt, lh_bool_false), lh_bool_false);
            stmt = lh_web_js_node_get_next(node, stmt);
        }
        return lh_bool_true;
    }

    case lh_web_js_kind_var: {
        const lh_web_js_node_t *decl = lh_web_js_node_get_first(node);
        while (lh_null_ne(decl))
        {
            lh_u16_t slot = 0U;
            lh_return_ifn(lh_web_js_vm_program_try_intern_var(program,
                                                              lh_web_js_node_get_name_view(decl),
                                                              lh_addr_of(slot)),
                          lh_bool_false);
            const lh_web_js_node_t *init = lh_web_js_node_get_first(decl);
            if (lh_null_ne(init))
            {
                lh_return_ifn(lh_web_js_vm_compile_expr(program, init), lh_bool_false);
                lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_store_var);
                lh_web_js_vm_program_emit_u16(program, slot);
                lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
            }
            decl = lh_web_js_node_get_next(node, decl);
        }
        return lh_bool_true;
    }

    case lh_web_js_kind_if: {
        const lh_web_js_node_t *test = lh_web_js_node_get_first(node);
        const lh_web_js_node_t *conseq = lh_web_js_node_get_next(node, test);
        const lh_web_js_node_t *alt = lh_web_js_node_get_next(node, conseq);

        lh_return_ifn(lh_web_js_vm_compile_expr(program, test), lh_bool_false);
        const lh_usize_t to_alt =
            lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump_if_false);
        lh_return_ifn(lh_web_js_vm_compile_stmt(program, conseq, lh_bool_false), lh_bool_false);
        if (lh_null_ne(alt))
        {
            const lh_usize_t to_end =
                lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);
            lh_web_js_vm_program_patch_u32(
                program, to_alt,
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));
            lh_return_ifn(lh_web_js_vm_compile_stmt(program, alt, lh_bool_false), lh_bool_false);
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
            lh_return_ifn(lh_web_js_vm_compile_stmt(program, init, lh_bool_false), lh_bool_false);
        }
        else if (!lh_web_js_node_has_kind(init, lh_web_js_kind_empty))
        {
            lh_return_ifn(lh_web_js_vm_compile_expr(program, init), lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
        }

        const lh_u32_t loop_start =
            lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program));
        lh_usize_t to_end = 0U;
        const lh_bool_t has_test = !lh_web_js_node_has_kind(test, lh_web_js_kind_empty);
        if (has_test)
        {
            lh_return_ifn(lh_web_js_vm_compile_expr(program, test), lh_bool_false);
            to_end = lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump_if_false);
        }

        lh_return_ifn(lh_web_js_vm_compile_stmt(program, body, lh_bool_false), lh_bool_false);

        if (!lh_web_js_node_has_kind(update, lh_web_js_kind_empty))
        {
            lh_return_ifn(lh_web_js_vm_compile_expr(program, update), lh_bool_false);
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_pop);
        }

        const lh_usize_t back = lh_web_js_vm_program_emit_jump(program, lh_web_js_vm_opcode_jump);
        lh_web_js_vm_program_patch_u32(program, back, loop_start);

        if (has_test)
        {
            lh_web_js_vm_program_patch_u32(
                program, to_end,
                lh_cast_static(lh_u32_t, lh_web_js_vm_program_get_code_size(program)));
        }
        return lh_bool_true;
    }

    case lh_web_js_kind_return: {
        const lh_web_js_node_t *arg = lh_web_js_node_get_first(node);
        if (lh_null_ne(arg))
        {
            lh_return_ifn(lh_web_js_vm_compile_expr(program, arg), lh_bool_false);
        }
        else
        {
            lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_push_undefined);
        }
        lh_web_js_vm_program_emit_u8(program, lh_web_js_vm_opcode_return);
        return lh_bool_true;
    }

    case lh_web_js_kind_program: {
        const lh_web_js_node_t *stmt = lh_web_js_node_get_first(node);
        while (lh_null_ne(stmt))
        {
            const lh_web_js_node_t *next = lh_web_js_node_get_next(node, stmt);
            const lh_bool_t is_last_expr =
                lh_null_eq(next) && lh_web_js_node_has_kind(stmt, lh_web_js_kind_expression);
            lh_return_ifn(lh_web_js_vm_compile_stmt(program, stmt, is_last_expr), lh_bool_false);
            stmt = next;
        }
        return lh_bool_true;
    }

    default:
        return lh_bool_false;
    }
}

lh_bool_t
lh_web_js_vm_try_compile(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node)
{
    lh_return_if(lh_null_eq(program) || lh_null_eq(node), lh_bool_false);
    if (lh_web_js_node_has_kind(node, lh_web_js_kind_program) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_block) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_var) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_if) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_for) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_return) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_expression) ||
        lh_web_js_node_has_kind(node, lh_web_js_kind_empty))
    {
        return lh_web_js_vm_compile_stmt(program, node, lh_bool_true);
    }
    return lh_web_js_vm_compile_expr(program, node);
}
