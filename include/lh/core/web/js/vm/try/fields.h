/**
 * @file fields.h
 * @brief Members of ::lh_web_js_vm_try_t.
 */

#ifndef LH_WEB_JS_VM_TRY_FIELDS_H
#define LH_WEB_JS_VM_TRY_FIELDS_H

/**
 * @def lh_web_js_vm_try_fields
 * @brief Catch handler bytecode offset, saved operand stack depth, and active frame depth.
 */
#define lh_web_js_vm_try_fields(u32_type, size_type)                                               \
    u32_type catch_pc;                                                                             \
    size_type stack_len;                                                                           \
    size_type frame_depth

#endif /* LH_WEB_JS_VM_TRY_FIELDS_H */
