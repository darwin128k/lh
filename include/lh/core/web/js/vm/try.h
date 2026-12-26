/**
 * @file try.h
 * @brief Exception handler frame (::lh_web_js_vm_try_t) for the JS VM.
 */

#ifndef LH_WEB_JS_VM_TRY_H
#define LH_WEB_JS_VM_TRY_H

#include <lh/core/numeric/fixed/types.h>
#include <lh/core/web/js/vm/try/fields.h>

/** @brief Active `try`/`catch` handler entry pushed onto the VM handler stack. */
typedef struct lh_web_js_vm_try
{
    /** Members: ::lh_web_js_vm_try_fields. */
    lh_web_js_vm_try_fields(lh_u32_t, lh_usize_t);
} lh_web_js_vm_try_t;

#endif /* LH_WEB_JS_VM_TRY_H */
