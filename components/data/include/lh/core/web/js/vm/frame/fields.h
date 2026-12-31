/**
 * @file fields.h
 * @brief Members of ::lh_web_js_vm_frame_t.
 */

#ifndef LH_WEB_JS_VM_FRAME_FIELDS_H
#define LH_WEB_JS_VM_FRAME_FIELDS_H

/**
 * @def lh_web_js_vm_frame_fields
 * @brief Return bytecode offset, local base index, and local count for one active call.
 */
#define lh_web_js_vm_frame_fields(u32_type, size_type, value_type)                                 \
    u32_type return_pc;                                                                            \
    size_type local_base;                                                                          \
    size_type local_count;                                                                         \
    size_type closure_idx;                                                                         \
    value_type this_val

#endif /* LH_WEB_JS_VM_FRAME_FIELDS_H */
