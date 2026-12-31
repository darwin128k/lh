/**
 * @file closure.h
 * @brief Runtime JavaScript closure (::lh_web_js_vm_closure_t).
 */

#ifndef LH_WEB_JS_VM_CLOSURE_H
#define LH_WEB_JS_VM_CLOSURE_H

#include <lh/core/array.h>
#include <lh/core/web/js/vm/closure/fields.h>

/** @brief Runtime function instance pairing a compiled ::lh_web_js_vm_fn_t with upvalues. */
struct lh_web_js_vm_closure
{
    /** Members: ::lh_web_js_vm_closure_fields. */
    lh_web_js_vm_closure_fields(lh_u16_t, lh_array_t);
};

/** @copybrief lh_web_js_vm_closure */
typedef struct lh_web_js_vm_closure lh_web_js_vm_closure_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Initialize @p self for function @p fn_idx with an empty upvalue list. */
lh_void
lh_web_js_vm_closure_init(lh_web_js_vm_closure_t *self, lh_u16_t fn_idx);

/** @brief Release upvalue index array owned by @p self. */
lh_void
lh_web_js_vm_closure_deinit(lh_web_js_vm_closure_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_VM_CLOSURE_H */
