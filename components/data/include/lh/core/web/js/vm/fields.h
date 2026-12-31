/**
 * @file fields.h
 * @brief Members of ::lh_web_js_vm_t.
 */

#ifndef LH_WEB_JS_VM_FIELDS_H
#define LH_WEB_JS_VM_FIELDS_H

/**
 * @def lh_web_js_vm_fields
 * @brief Underlying ::lh_vm_t runner, borrowed program, operand stack, variable
 *        slots, final result value, and fault flag.
 */
#define lh_web_js_vm_fields(vm_type, program_type, array_type, value_type, bool_type, size_type)   \
    vm_type vm;                                                                                    \
    const program_type *program;                                                                   \
    array_type stack;                                                                              \
    array_type vars;                                                                               \
    array_type locals;                                                                             \
    array_type local_upvals;                                                                       \
    array_type frames;                                                                             \
    array_type trys;                                                                               \
    array_type upvalues;                                                                           \
    array_type closures;                                                                           \
    array_type objects;                                                                            \
    array_type natives;                                                                            \
    value_type result;                                                                             \
    size_type gc_threshold;                                                                        \
    bool_type has_error

#endif /* LH_WEB_JS_VM_FIELDS_H */
