/**
 * @file fn.h
 * @brief Native C host function signature for ::lh_web_js_vm_t.
 */

#ifndef LH_WEB_JS_VM_NATIVE_FN_H
#define LH_WEB_JS_VM_NATIVE_FN_H

#include <lh/core/web/js/value.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Native C function callable from JavaScript.
 *
 * @param context Borrowed host context passed when binding the function.
 * @param args    Array of @p argc argument values.
 * @param argc    Number of arguments supplied by the caller.
 * @param ret     Initialized return value (defaults to `undefined`).
 * @return ::lh_bool_true on success, ::lh_bool_false to raise a VM fault.
 */
typedef lh_bool_t(lh_web_js_vm_native_fn)(lh_ptr context, const lh_web_js_value_t *args,
                                          lh_usize_t argc, lh_web_js_value_t *ret);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_VM_NATIVE_FN_H */
