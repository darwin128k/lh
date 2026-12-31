/**
 * @file program.h
 * @brief Compiled JavaScript bytecode program: code bytes, constant pool, and variable slots.
 */

#ifndef LH_WEB_JS_VM_PROGRAM_H
#define LH_WEB_JS_VM_PROGRAM_H

#include <lh/core/web/js/value.h>
#include <lh/core/web/js/vm/fn.h>
#include <lh/core/web/js/vm/opcode.h>
#include <lh/core/web/js/vm/program/fields.h>
#include <lh/core/web/js/vm/upvalue.h>

/**
 * @struct lh_web_js_vm_program
 * @brief Owned bytecode, constant pool, and variable name table.
 */
struct lh_web_js_vm_program
{
    /** Members: ::lh_web_js_vm_program_fields. */
    lh_web_js_vm_program_fields(lh_array_t);
};

/** @copybrief lh_web_js_vm_program */
typedef struct lh_web_js_vm_program lh_web_js_vm_program_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Borrow the bytecode array (level 1). */
const lh_array_t *
lh_web_js_vm_program_get_code(const lh_web_js_vm_program_t *self);

/** @brief Access the mutable bytecode array (level 1). */
lh_array_t *
lh_web_js_vm_program_get_code_mut(lh_web_js_vm_program_t *self);

/** @brief Borrow the constant pool array (level 1). */
const lh_array_t *
lh_web_js_vm_program_get_consts(const lh_web_js_vm_program_t *self);

/** @brief Access the mutable constant pool array (level 1). */
lh_array_t *
lh_web_js_vm_program_get_consts_mut(lh_web_js_vm_program_t *self);

/** @brief Borrow the variable name array (level 1). */
const lh_array_t *
lh_web_js_vm_program_get_names(const lh_web_js_vm_program_t *self);

/** @brief Access the mutable variable name array (level 1). */
lh_array_t *
lh_web_js_vm_program_get_names_mut(lh_web_js_vm_program_t *self);

/** @brief Borrow the compiled function table (level 1). */
const lh_array_t *
lh_web_js_vm_program_get_funcs(const lh_web_js_vm_program_t *self);

/** @brief Access the mutable compiled function table (level 1). */
lh_array_t *
lh_web_js_vm_program_get_funcs_mut(lh_web_js_vm_program_t *self);

/** @brief Borrow the upvalue capture descriptor table (level 1). */
const lh_array_t *
lh_web_js_vm_program_get_upvals(const lh_web_js_vm_program_t *self);

/** @brief Access the mutable upvalue capture descriptor table (level 1). */
lh_array_t *
lh_web_js_vm_program_get_upvals_mut(lh_web_js_vm_program_t *self);

/** @brief Initialize empty bytecode, constant pool, and variable table (level 2). */
lh_void
lh_web_js_vm_program_init(lh_web_js_vm_program_t *self);

/** @brief Free all owned constants, variable names, and bytecode (level 2). */
lh_void
lh_web_js_vm_program_deinit(lh_web_js_vm_program_t *self);

/** @brief Current bytecode length in bytes (level 2). */
lh_usize_t
lh_web_js_vm_program_get_code_size(const lh_web_js_vm_program_t *self);

/** @brief Pointer to bytecode bytes (level 2). */
const lh_byte_t *
lh_web_js_vm_program_get_code_data(const lh_web_js_vm_program_t *self);

/** @brief Number of constants in the pool (level 2). */
lh_usize_t
lh_web_js_vm_program_get_const_count(const lh_web_js_vm_program_t *self);

/** @brief Borrow constant @p index from the pool (level 2). */
const lh_web_js_value_t *
lh_web_js_vm_program_get_const(const lh_web_js_vm_program_t *self, lh_u16_t index);

/** @brief Number of variable slots (level 2). */
lh_usize_t
lh_web_js_vm_program_get_var_count(const lh_web_js_vm_program_t *self);

/** @brief Borrow compiled function @p index; ::lh_null if out of range (level 2). */
const lh_web_js_vm_fn_t *
lh_web_js_vm_program_get_fn(const lh_web_js_vm_program_t *self, lh_u16_t index);

/** @brief Append one byte to the bytecode stream (level 3). */
lh_void
lh_web_js_vm_program_emit_u8(lh_web_js_vm_program_t *self, lh_u8_t value);

/** @brief Append a little-endian 16-bit unsigned integer (level 3). */
lh_void
lh_web_js_vm_program_emit_u16(lh_web_js_vm_program_t *self, lh_u16_t value);

/** @brief Append a little-endian 32-bit unsigned integer (level 3). */
lh_void
lh_web_js_vm_program_emit_u32(lh_web_js_vm_program_t *self, lh_u32_t value);

/** @brief Emit a jump opcode with placeholder target; returns the patch offset (level 3). */
lh_usize_t
lh_web_js_vm_program_emit_jump(lh_web_js_vm_program_t *self, lh_web_js_vm_opcode_t opcode);

/** @brief Patch a previously emitted 32-bit jump target at @p offset to @p target (level 3). */
lh_void
lh_web_js_vm_program_patch_u32(lh_web_js_vm_program_t *self, lh_usize_t offset, lh_u32_t target);

/** @brief Add a copy of @p value to the constant pool and return its `u16` index (level 3). */
lh_bool_t
lh_web_js_vm_program_try_add_const(lh_web_js_vm_program_t *self, const lh_web_js_value_t *value,
                                   lh_u16_t *out_index);

/** @brief Find or allocate a variable slot for @p name and return its `u16` index (level 3). */
lh_bool_t
lh_web_js_vm_program_try_intern_var(lh_web_js_vm_program_t *self, lh_str_view_t name,
                                    lh_u16_t *out_slot);

/** @brief Append a compiled function descriptor and return its `u16` index (level 3). */
lh_bool_t
lh_web_js_vm_program_try_add_fn(lh_web_js_vm_program_t *self, const lh_web_js_vm_fn_t *fn,
                                lh_u16_t *out_index);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_VM_PROGRAM_H */
