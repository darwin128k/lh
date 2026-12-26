/**
 * @file vm.h
 * @brief Bounded JavaScript bytecode execution built on ::lh_vm_t.
 *
 * ::lh_web_js_vm_t supplies the JavaScript instruction-set step callback
 * (::lh_web_js_vm_step) and operand stack/variable slots to ::lh_vm_run.
 * Budget-limited runs pause cleanly and can be resumed.
 */

#ifndef LH_WEB_JS_VM_H
#define LH_WEB_JS_VM_H

#include <lh/core/vm.h>
#include <lh/core/web/js/object.h>
#include <lh/core/web/js/op.h>
#include <lh/core/web/js/vm/closure.h>
#include <lh/core/web/js/vm/fields.h>
#include <lh/core/web/js/vm/frame.h>
#include <lh/core/web/js/vm/native/cb.h>
#include <lh/core/web/js/vm/program.h>

/**
 * @struct lh_web_js_vm
 * @brief Stack-based JavaScript VM state over ::lh_vm_t.
 */
struct lh_web_js_vm
{
    /** Members: ::lh_web_js_vm_fields. */
    lh_web_js_vm_fields(lh_vm_t, lh_web_js_vm_program_t, lh_array_t, lh_web_js_value_t, lh_bool_t,
                        lh_usize_t);
};

/** @copybrief lh_web_js_vm */
typedef struct lh_web_js_vm lh_web_js_vm_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Borrow the underlying ::lh_vm_t runner (level 1). */
const lh_vm_t *
lh_web_js_vm_get_vm(const lh_web_js_vm_t *self);

/** @brief Access the mutable ::lh_vm_t runner (level 1). */
lh_vm_t *
lh_web_js_vm_get_vm_mut(lh_web_js_vm_t *self);

/** @brief Borrow the executed program (level 1). */
const lh_web_js_vm_program_t *
lh_web_js_vm_get_program(const lh_web_js_vm_t *self);

/** @brief Store the borrowed program (level 1). */
lh_void
lh_web_js_vm_set_program(lh_web_js_vm_t *self, const lh_web_js_vm_program_t *program);

/** @brief Borrow the operand stack (level 1). */
const lh_array_t *
lh_web_js_vm_get_stack(const lh_web_js_vm_t *self);

/** @brief Access the mutable operand stack (level 1). */
lh_array_t *
lh_web_js_vm_get_stack_mut(lh_web_js_vm_t *self);

/** @brief Borrow the variable slots array (level 1). */
const lh_array_t *
lh_web_js_vm_get_vars(const lh_web_js_vm_t *self);

/** @brief Access the mutable variable slots array (level 1). */
lh_array_t *
lh_web_js_vm_get_vars_mut(lh_web_js_vm_t *self);

/** @brief Borrow the local variable stack (level 1). */
const lh_array_t *
lh_web_js_vm_get_locals(const lh_web_js_vm_t *self);

/** @brief Access the mutable local variable stack (level 1). */
lh_array_t *
lh_web_js_vm_get_locals_mut(lh_web_js_vm_t *self);

/** @brief Borrow the call frame stack (level 1). */
const lh_array_t *
lh_web_js_vm_get_frames(const lh_web_js_vm_t *self);

/** @brief Access the mutable call frame stack (level 1). */
lh_array_t *
lh_web_js_vm_get_frames_mut(lh_web_js_vm_t *self);

/** @brief Borrow the managed object pool (level 1). */
const lh_array_t *
lh_web_js_vm_get_objects(const lh_web_js_vm_t *self);

/** @brief Access the mutable managed object pool (level 1). */
lh_array_t *
lh_web_js_vm_get_objects_mut(lh_web_js_vm_t *self);

/** @brief Borrow the native host function table (level 1). */
const lh_array_t *
lh_web_js_vm_get_natives(const lh_web_js_vm_t *self);

/** @brief Access the mutable native host function table (level 1). */
lh_array_t *
lh_web_js_vm_get_natives_mut(lh_web_js_vm_t *self);

/** @brief Borrow the per-local upvalue index table (level 1). */
const lh_array_t *
lh_web_js_vm_get_local_upvals(const lh_web_js_vm_t *self);

/** @brief Access the mutable per-local upvalue index table (level 1). */
lh_array_t *
lh_web_js_vm_get_local_upvals_mut(lh_web_js_vm_t *self);

/** @brief Borrow the boxed upvalue cell pool (level 1). */
const lh_array_t *
lh_web_js_vm_get_upvalues(const lh_web_js_vm_t *self);

/** @brief Access the mutable boxed upvalue cell pool (level 1). */
lh_array_t *
lh_web_js_vm_get_upvalues_mut(lh_web_js_vm_t *self);

/** @brief Borrow the active closure table (level 1). */
const lh_array_t *
lh_web_js_vm_get_closures(const lh_web_js_vm_t *self);

/** @brief Access the mutable active closure table (level 1). */
lh_array_t *
lh_web_js_vm_get_closures_mut(lh_web_js_vm_t *self);

/** @brief Borrow the active exception handler stack (level 1). */
const lh_array_t *
lh_web_js_vm_get_trys(const lh_web_js_vm_t *self);

/** @brief Access the mutable active exception handler stack (level 1). */
lh_array_t *
lh_web_js_vm_get_trys_mut(lh_web_js_vm_t *self);

/** @brief Borrow the result value (level 1). */
const lh_web_js_value_t *
lh_web_js_vm_get_result(const lh_web_js_vm_t *self);

/** @brief Access the mutable result value (level 1). */
lh_web_js_value_t *
lh_web_js_vm_get_result_mut(lh_web_js_vm_t *self);

/** @brief True if execution encountered a runtime fault (level 1). */
lh_bool_t
lh_web_js_vm_has_error(const lh_web_js_vm_t *self);

/** @brief Set the runtime fault flag (level 1). */
lh_void
lh_web_js_vm_set_has_error(lh_web_js_vm_t *self, lh_bool_t has_error);

/** @brief Current object count threshold before automatic GC (level 1). */
lh_usize_t
lh_web_js_vm_get_gc_threshold(const lh_web_js_vm_t *self);

/** @brief Set object count threshold before automatic GC (level 1). */
lh_void
lh_web_js_vm_set_gc_threshold(lh_web_js_vm_t *self, lh_usize_t gc_threshold);

/** @brief Initialize @p self to execute borrowed @p program (level 2). */
lh_void
lh_web_js_vm_init(lh_web_js_vm_t *self, const lh_web_js_vm_program_t *program);

/** @brief Free operand stack, variable slots, and result storage (level 2). */
lh_void
lh_web_js_vm_deinit(lh_web_js_vm_t *self);

/** @brief Push a copy of @p value onto the operand stack (level 2). */
lh_void
lh_web_js_vm_push(lh_web_js_vm_t *self, const lh_web_js_value_t *value);

/** @brief Release local value, upvalue-indirection, and `this` slots for @p frame (level 2). */
lh_void
lh_web_js_vm_pop_frame_locals(lh_web_js_vm_t *self, lh_web_js_vm_frame_t *frame);

/** @brief Invoke JS or native @p callee with @p this_val and @p args, popping @p pop_count stack items (level 3). */
lh_vm_result_t
lh_web_js_vm_invoke(lh_web_js_vm_t *self, const lh_web_js_value_t *callee,
                    const lh_web_js_value_t *this_val, const lh_web_js_value_t *args,
                    lh_usize_t argc, lh_usize_t pop_count, lh_u32_t return_pc, lh_usize_t *next_pc);

/** @brief Dispatch built-in array or string method @p method_name on @p receiver (level 3). */
lh_bool_t
lh_web_js_vm_try_builtin_method(lh_web_js_vm_t *self, lh_web_js_value_t *receiver,
                                lh_str_view_t method_name, const lh_web_js_value_t *args,
                                lh_usize_t argc, lh_web_js_value_t *out);

/** @brief Clamp JS `slice(start, end)` bounds (supporting negative indices) into `[0, len]` (level 2). */
lh_void
lh_web_js_vm_clamp_slice(lh_usize_t len, const lh_web_js_value_t *args, lh_usize_t argc,
                         lh_usize_t *out_start, lh_usize_t *out_end);

/** @brief Pop top of stack into initialized @p out; false if stack is empty (level 2). */
lh_bool_t
lh_web_js_vm_try_pop(lh_web_js_vm_t *self, lh_web_js_value_t *out);

/** @brief Allocate a VM-managed object or array and register it for cleanup on deinit (level 2). */
lh_web_js_object_t *
lh_web_js_vm_new_object(lh_web_js_vm_t *self, lh_bool_t is_array);

/** @brief Mark reachable objects starting from @p value during GC (level 2). */
lh_void
lh_web_js_vm_gc_mark_value(lh_web_js_vm_t *self, const lh_web_js_value_t *value,
                           lh_array_t *closure_marks);

/** @brief Run mark-and-sweep GC over VM-managed objects; returns count of freed objects (level 3). */
lh_usize_t
lh_web_js_vm_gc(lh_web_js_vm_t *self);

/** @brief Bind a native C host function to global variable @p name in the VM (level 3). */
lh_bool_t
lh_web_js_vm_try_bind_native(lh_web_js_vm_t *self, lh_str_view_t name, lh_web_js_vm_native_cb fn,
                             lh_ptr context);

/** @brief Apply unary @p op to @p operand into @p out; false on unsupported op (level 3). */
lh_bool_t
lh_web_js_vm_try_eval_unary(lh_web_js_op_t op, const lh_web_js_value_t *operand,
                            lh_web_js_value_t *out);

/** @brief Apply binary @p op to @p left and @p right into @p out; false on unsupported op (level 3). */
lh_bool_t
lh_web_js_vm_try_eval_binary(lh_web_js_op_t op, const lh_web_js_value_t *left,
                             const lh_web_js_value_t *right, lh_web_js_value_t *out);

/** @brief ::lh_vm_step_fn callback executing one JS bytecode instruction (level 4). */
lh_vm_result_t
lh_web_js_vm_step(lh_ptr context, const lh_byte_t *instruction, lh_usize_t remaining,
                  lh_usize_t *next_pc);

/**
 * @brief Execute up to @p budget JS instructions via ::lh_vm_run (level 5).
 *
 * On ::lh_vm_result_end or ::lh_vm_result_halt, ::lh_web_js_vm_get_result
 * holds the final/returned value. On ::lh_vm_result_budget, call again to resume.
 */
lh_vm_result_t
lh_web_js_vm_run(lh_web_js_vm_t *self, lh_usize_t budget);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_VM_H */
