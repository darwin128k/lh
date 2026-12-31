/**
 * @file opcode.h
 * @brief ::lh_web_js_vm_opcode_t — bytecode instructions for the JS VM.
 */

#ifndef LH_WEB_JS_VM_OPCODE_H
#define LH_WEB_JS_VM_OPCODE_H

/** @brief Bytecode opcodes executed by ::lh_web_js_vm_step on ::lh_vm_t. */
typedef enum lh_web_js_vm_opcode
{
    lh_web_js_vm_opcode_halt = 0,       /**< Stop execution and keep current result. */
    lh_web_js_vm_opcode_push_const,     /**< Push constant `u16` index. */
    lh_web_js_vm_opcode_push_undefined, /**< Push `undefined`. */
    lh_web_js_vm_opcode_push_null,      /**< Push `null`. */
    lh_web_js_vm_opcode_push_true,      /**< Push `true`. */
    lh_web_js_vm_opcode_push_false,     /**< Push `false`. */
    lh_web_js_vm_opcode_pop,            /**< Pop and discard top of stack. */
    lh_web_js_vm_opcode_dup,            /**< Duplicate top of stack. */
    lh_web_js_vm_opcode_load_var,       /**< Push variable at `u16` slot. */
    lh_web_js_vm_opcode_store_var,      /**< Store top of stack into `u16` slot (keeps value). */
    lh_web_js_vm_opcode_unary,          /**< Unary op `u8` (::lh_web_js_op_t). */
    lh_web_js_vm_opcode_binary,         /**< Binary op `u8` (::lh_web_js_op_t). */
    lh_web_js_vm_opcode_jump,           /**< Unconditional jump to `u32` byte offset. */
    lh_web_js_vm_opcode_jump_if_false,  /**< Pop top; jump to `u32` offset if `!ToBoolean`. */
    lh_web_js_vm_opcode_jump_if_true,   /**< Pop top; jump to `u32` offset if `ToBoolean`. */
    lh_web_js_vm_opcode_return,         /**< Pop result and return from call frame (or halt). */
    lh_web_js_vm_opcode_make_fn,        /**< Push function value for `u16` function index. */
    lh_web_js_vm_opcode_call,           /**< Call callee below `u8` arguments on stack. */
    lh_web_js_vm_opcode_load_local,     /**< Push local variable at `u16` frame slot. */
    lh_web_js_vm_opcode_store_local,    /**< Store top into `u16` frame slot (keeps value). */
    lh_web_js_vm_opcode_new_array,      /**< Pop `u16` elements and push new array object. */
    lh_web_js_vm_opcode_new_object,     /**< Pop `u16` (key, val) pairs and push new object. */
    lh_web_js_vm_opcode_get_prop,       /**< Pop object; push property named by `u16` const. */
    lh_web_js_vm_opcode_set_prop,       /**< Pop val, object; set property `u16` const; push val. */
    lh_web_js_vm_opcode_get_index,      /**< Pop index, object; push `object[index]`. */
    lh_web_js_vm_opcode_set_index,      /**< Pop val, index, object; set `object[index]=val`; push val. */
    lh_web_js_vm_opcode_load_upvalue,   /**< Push captured upvalue at `u16` slot. */
    lh_web_js_vm_opcode_store_upvalue,  /**< Store top into captured upvalue `u16` slot (keeps value). */
    lh_web_js_vm_opcode_push_try,       /**< Push exception handler targeting `u32` catch offset. */
    lh_web_js_vm_opcode_pop_try,        /**< Pop active exception handler on normal block exit. */
    lh_web_js_vm_opcode_throw,          /**< Pop value and unwind to nearest handler (or fault). */
    lh_web_js_vm_opcode_push_this,      /**< Push current frame's `this` value (`undefined` at top). */
    lh_web_js_vm_opcode_call_method,    /**< Call `callee` with `receiver` and `u8` args on stack. */
    lh_web_js_vm_opcode_call_prop       /**< Call `receiver.prop(u16 const)` with `u8` args on stack. */
} lh_web_js_vm_opcode_t;

#endif /* LH_WEB_JS_VM_OPCODE_H */
