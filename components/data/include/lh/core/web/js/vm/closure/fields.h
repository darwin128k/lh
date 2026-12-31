/**
 * @file fields.h
 * @brief Members of ::lh_web_js_vm_closure_t.
 */

#ifndef LH_WEB_JS_VM_CLOSURE_FIELDS_H
#define LH_WEB_JS_VM_CLOSURE_FIELDS_H

/**
 * @def lh_web_js_vm_closure_fields
 * @brief Function descriptor index and captured upvalue cell indices.
 */
#define lh_web_js_vm_closure_fields(u16_type, array_type)                                          \
    u16_type fn_idx;                                                                               \
    array_type upvals

#endif /* LH_WEB_JS_VM_CLOSURE_FIELDS_H */
