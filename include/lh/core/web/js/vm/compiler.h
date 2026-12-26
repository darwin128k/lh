/**
 * @file compiler.h
 * @brief Compile an ::lh_web_js_node_t AST into an ::lh_web_js_vm_program_t.
 */

#ifndef LH_WEB_JS_VM_COMPILER_H
#define LH_WEB_JS_VM_COMPILER_H

#include <lh/core/web/js/node.h>
#include <lh/core/web/js/vm/program.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Return the underlying binary operator for a compound assignment, or ::lh_web_js_op_none. */
lh_web_js_op_t
lh_web_js_vm_compound_assign_base_op(lh_web_js_op_t op);

/** @brief Intern @p num in the constant pool and emit a push instruction. */
lh_bool_t
lh_web_js_vm_emit_number(lh_web_js_vm_program_t *program, lh_real_t num);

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
