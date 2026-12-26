/**
 * @file scope.h
 * @brief Compile-time lexical scope chain (::lh_web_js_vm_scope_t) for locals and upvalues.
 */

#ifndef LH_WEB_JS_VM_SCOPE_H
#define LH_WEB_JS_VM_SCOPE_H

#include <lh/core/array.h>

/** @brief Lexical function scope used during bytecode compilation. */
struct lh_web_js_vm_scope
{
    struct lh_web_js_vm_scope *outer;
    lh_array_t locals;
    lh_array_t upvals;
};

/** @copybrief lh_web_js_vm_scope */
typedef struct lh_web_js_vm_scope lh_web_js_vm_scope_t;

#endif /* LH_WEB_JS_VM_SCOPE_H */
