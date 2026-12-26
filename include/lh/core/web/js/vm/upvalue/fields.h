/**
 * @file fields.h
 * @brief Members of ::lh_web_js_vm_upvalue_desc_t.
 */

#ifndef LH_WEB_JS_VM_UPVALUE_FIELDS_H
#define LH_WEB_JS_VM_UPVALUE_FIELDS_H

/**
 * @def lh_web_js_vm_upvalue_fields
 * @brief Capture source flag (`is_local`) and slot index in enclosing scope.
 */
#define lh_web_js_vm_upvalue_fields(bool_type, u16_type)                                           \
    bool_type is_local;                                                                            \
    u16_type index

#endif /* LH_WEB_JS_VM_UPVALUE_FIELDS_H */
