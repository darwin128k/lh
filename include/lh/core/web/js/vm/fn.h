/**
 * @file fn.h
 * @brief Compiled JavaScript function descriptor (::lh_web_js_vm_fn_t).
 */

#ifndef LH_WEB_JS_VM_FN_H
#define LH_WEB_JS_VM_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/void.h>
#include <lh/core/web/js/vm/fn/fields.h>

/**
 * @struct lh_web_js_vm_fn
 * @brief Entry point and frame layout for a compiled JS function.
 */
struct lh_web_js_vm_fn
{
    /** Members: ::lh_web_js_vm_fn_fields. */
    lh_web_js_vm_fn_fields(lh_u32_t, lh_u16_t);
};

/** @copybrief lh_web_js_vm_fn */
typedef struct lh_web_js_vm_fn lh_web_js_vm_fn_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Bytecode entry offset of @p self (level 1). */
lh_u32_t
lh_web_js_vm_fn_get_entry(const lh_web_js_vm_fn_t *self);

/** @brief Store bytecode entry offset of @p self (level 1). */
lh_void
lh_web_js_vm_fn_set_entry(lh_web_js_vm_fn_t *self, lh_u32_t entry);

/** @brief Declared parameter count of @p self (level 1). */
lh_u16_t
lh_web_js_vm_fn_get_arity(const lh_web_js_vm_fn_t *self);

/** @brief Store declared parameter count of @p self (level 1). */
lh_void
lh_web_js_vm_fn_set_arity(lh_web_js_vm_fn_t *self, lh_u16_t arity);

/** @brief Total local variable slots (including parameters) of @p self (level 1). */
lh_u16_t
lh_web_js_vm_fn_get_local_count(const lh_web_js_vm_fn_t *self);

/** @brief Store total local variable slots of @p self (level 1). */
lh_void
lh_web_js_vm_fn_set_local_count(lh_web_js_vm_fn_t *self, lh_u16_t local_count);

/** @brief Starting index in program upvalue descriptor table (level 1). */
lh_u16_t
lh_web_js_vm_fn_get_upval_begin(const lh_web_js_vm_fn_t *self);

/** @brief Store starting index in program upvalue descriptor table (level 1). */
lh_void
lh_web_js_vm_fn_set_upval_begin(lh_web_js_vm_fn_t *self, lh_u16_t upval_begin);

/** @brief Number of upvalues captured by @p self (level 1). */
lh_u16_t
lh_web_js_vm_fn_get_upval_count(const lh_web_js_vm_fn_t *self);

/** @brief Store number of upvalues captured by @p self (level 1). */
lh_void
lh_web_js_vm_fn_set_upval_count(lh_web_js_vm_fn_t *self, lh_u16_t upval_count);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_VM_FN_H */
