/**
 * @file gc.h
 * @brief Mark-and-sweep garbage collector for VM-managed ::lh_web_js_object_t instances.
 */

#ifndef LH_WEB_JS_VM_GC_H
#define LH_WEB_JS_VM_GC_H

#include <lh/core/web/js/vm.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Mark reachable objects starting from @p value during GC (level 2).
 *
 * Recursively marks ::lh_web_js_object_t properties and indexed elements, as well as
 * upvalue slots referenced by reachable closures (using @p closure_marks to avoid cycles).
 */
lh_void
lh_web_js_vm_gc_mark_value(lh_web_js_vm_t *self, const lh_web_js_value_t *value,
                           lh_array_t *closure_marks);

/**
 * @brief Run mark-and-sweep GC over VM-managed objects; returns count of freed objects (level 3).
 *
 * Marks from stack, globals, locals, active call frames (`this` and closures), and `result`,
 * then destroys unreachable objects and updates the automatic GC threshold.
 */
lh_usize_t
lh_web_js_vm_gc(lh_web_js_vm_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_VM_GC_H */
