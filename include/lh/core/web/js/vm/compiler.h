/**
 * @file compiler.h
 * @brief Compile an ::lh_web_js_node_t AST into an ::lh_web_js_vm_program_t.
 */

#ifndef LH_WEB_JS_VM_COMPILER_H
#define LH_WEB_JS_VM_COMPILER_H

#include <lh/core/web/js/node.h>
#include <lh/core/web/js/vm/program.h>
#include <lh/core/web/js/vm/scope.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Return the underlying binary operator for a compound assignment, or ::lh_web_js_op_none. */
lh_web_js_op_t
lh_web_js_vm_compound_assign_base_op(lh_web_js_op_t op);

/** @brief Intern @p num in the constant pool and emit a push instruction. */
lh_bool_t
lh_web_js_vm_emit_number(lh_web_js_vm_program_t *program, lh_real_t num);

/** @brief Intern @p str in the constant pool and return its `u16` index. */
lh_bool_t
lh_web_js_vm_intern_string(lh_web_js_vm_program_t *program, lh_str_view_t str, lh_u16_t *out_idx);

/** @brief Compile a statement AST node with optional @p locals and @p breaks patch list. */
lh_bool_t
lh_web_js_vm_compile_stmt_ctx(lh_web_js_vm_program_t *program, lh_array_t *locals,
                              lh_array_t *breaks, const lh_web_js_node_t *node,
                              lh_bool_t keep_value);

/** @brief Look up @p name in function-local table @p locals; false if absent or null @p locals. */
lh_bool_t
lh_web_js_vm_find_local(const lh_array_t *locals, lh_str_view_t name, lh_u16_t *out_slot);

/** @brief Find or allocate a local slot for @p name in @p locals. */
lh_bool_t
lh_web_js_vm_intern_local(lh_array_t *locals, lh_str_view_t name, lh_u16_t *out_slot);

/** @brief Resolve @p name against @p scope locals, enclosing upvalues, or @p program globals. */
lh_bool_t
lh_web_js_vm_resolve_scope(lh_web_js_vm_program_t *program, lh_web_js_vm_scope_t *scope,
                           lh_str_view_t name, lh_u8_t *out_kind, lh_u16_t *out_slot);

/** @brief Compile an expression AST node into @p program within @p scope. */
lh_bool_t
lh_web_js_vm_compile_expr_scope(lh_web_js_vm_program_t *program, lh_web_js_vm_scope_t *scope,
                                const lh_web_js_node_t *node);

/** @brief Patch all jump offset sites in @p jumps to @p target_pc. */
lh_void
lh_web_js_vm_patch_jumps(lh_web_js_vm_program_t *program, const lh_array_t *jumps,
                         lh_u32_t target_pc);

/** @brief Compile a statement AST node into @p program within @p scope, @p breaks, and @p
 * continues. */
lh_bool_t
lh_web_js_vm_compile_stmt_scope(lh_web_js_vm_program_t *program, lh_web_js_vm_scope_t *scope,
                                lh_array_t *breaks, lh_array_t *continues,
                                const lh_web_js_node_t *node, lh_bool_t keep_value);

/** @brief Compile a function node within @p outer_scope, returning its descriptor index. */
lh_bool_t
lh_web_js_vm_compile_function_scope(lh_web_js_vm_program_t *program,
                                    lh_web_js_vm_scope_t *outer_scope, const lh_web_js_node_t *node,
                                    lh_u16_t *out_fn_idx);

/** @brief Resolve @p name against @p locals first, then @p program globals. */
lh_bool_t
lh_web_js_vm_resolve_var(lh_web_js_vm_program_t *program, lh_array_t *locals, lh_str_view_t name,
                         lh_bool_t *out_is_local, lh_u16_t *out_slot);

/** @brief Compile an expression AST node into @p program with optional function @p locals. */
lh_bool_t
lh_web_js_vm_compile_expr_in(lh_web_js_vm_program_t *program, lh_array_t *locals,
                             const lh_web_js_node_t *node);

/** @brief Compile a statement AST node into @p program with optional function @p locals. */
lh_bool_t
lh_web_js_vm_compile_stmt_in(lh_web_js_vm_program_t *program, lh_array_t *locals,
                             const lh_web_js_node_t *node, lh_bool_t keep_value);

/** @brief Compile a function declaration or expression into @p program, returning its index. */
lh_bool_t
lh_web_js_vm_compile_function(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node,
                              lh_u16_t *out_fn_idx);

/** @brief Compile an expression AST node into @p program, leaving its value on the stack. */
lh_bool_t
lh_web_js_vm_compile_expr(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node);

/** @brief Compile a statement AST node; @p keep_value keeps an expression statement's result. */
lh_bool_t
lh_web_js_vm_compile_stmt(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node,
                          lh_bool_t keep_value);

/**
 * @brief Compile @p node (expression, statement, or program) into @p program.
 *
 * Expression statements leave their value as the last expression result when
 * executed at top level if followed by ::lh_web_js_vm_opcode_halt.
 *
 * @return ::lh_bool_true on success, ::lh_bool_false on unsupported AST shapes.
 */
lh_bool_t
lh_web_js_vm_try_compile(lh_web_js_vm_program_t *program, const lh_web_js_node_t *node);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_VM_COMPILER_H */
