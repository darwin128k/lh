/**
 * @file fields.h
 * @brief Members of ::lh_web_js_vm_fn_t.
 */

#ifndef LH_WEB_JS_VM_FN_FIELDS_H
#define LH_WEB_JS_VM_FN_FIELDS_H

/**
 * @def lh_web_js_vm_fn_fields
 * @brief Bytecode entry offset, parameter count, and local slot count.
 */
#define lh_web_js_vm_fn_fields(u32_type, u16_type)                                                 \
    u32_type entry;                                                                                \
    u16_type arity;                                                                                \
    u16_type local_count;                                                                          \
    u16_type upval_begin;                                                                          \
    u16_type upval_count

#endif /* LH_WEB_JS_VM_FN_FIELDS_H */
