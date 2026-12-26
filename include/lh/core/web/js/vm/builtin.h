/**
 * @file builtin.h
 * @brief Built-in array and string method dispatch for ::lh_web_js_vm_t.
 */

#ifndef LH_WEB_JS_VM_BUILTIN_H
#define LH_WEB_JS_VM_BUILTIN_H

#include <lh/core/web/js/vm.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Clamp JS `slice(start, end)` bounds (supporting negative indices) into `[0, len]` (level 2).
 */
lh_void
lh_web_js_vm_clamp_slice(lh_usize_t len, const lh_web_js_value_t *args, lh_usize_t argc,
                         lh_usize_t *out_start, lh_usize_t *out_end);

/**
 * @brief Dispatch built-in array (`push`, `pop`, `join`, `slice`, `indexOf`) or string
 *        (`charAt`, `charCodeAt`, `slice`, `indexOf`) method @p method_name on @p receiver (level 3).
 *
 * @return ::lh_bool_true if @p method_name matched a built-in method and wrote @p out.
 */
lh_bool_t
lh_web_js_vm_try_builtin_method(lh_web_js_vm_t *self, lh_web_js_value_t *receiver,
                                lh_str_view_t method_name, const lh_web_js_value_t *args,
                                lh_usize_t argc, lh_web_js_value_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_VM_BUILTIN_H */
