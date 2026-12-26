/**
 * @file upvalue.h
 * @brief Compile-time upvalue capture descriptor (::lh_web_js_vm_upvalue_desc_t).
 */

#ifndef LH_WEB_JS_VM_UPVALUE_H
#define LH_WEB_JS_VM_UPVALUE_H

#include <lh/core/bool.h>
#include <lh/core/web/js/vm/upvalue/fields.h>

/** @brief Describes one captured variable from an enclosing function scope. */
typedef struct lh_web_js_vm_upvalue_desc
{
    /** Members: ::lh_web_js_vm_upvalue_fields. */
    lh_web_js_vm_upvalue_fields(lh_bool_t, lh_u16_t);
} lh_web_js_vm_upvalue_desc_t;

#endif /* LH_WEB_JS_VM_UPVALUE_H */
