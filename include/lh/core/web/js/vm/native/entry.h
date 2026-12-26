/**
 * @file entry.h
 * @brief Native host function binding entry (::lh_web_js_vm_native_entry_t).
 */

#ifndef LH_WEB_JS_VM_NATIVE_ENTRY_H
#define LH_WEB_JS_VM_NATIVE_ENTRY_H

#include <lh/core/web/js/vm/native/cb.h>

/** @brief Bound native C callback and borrowed host context. */
typedef struct lh_web_js_vm_native_entry
{
    lh_web_js_vm_native_cb fn;
    lh_ptr context;
} lh_web_js_vm_native_entry_t;

#endif /* LH_WEB_JS_VM_NATIVE_ENTRY_H */
