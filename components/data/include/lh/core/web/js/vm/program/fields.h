/**
 * @file fields.h
 * @brief Members of ::lh_web_js_vm_program_t.
 */

#ifndef LH_WEB_JS_VM_PROGRAM_FIELDS_H
#define LH_WEB_JS_VM_PROGRAM_FIELDS_H

/**
 * @def lh_web_js_vm_program_fields
 * @brief Bytecode stream, constant pool, and variable name table.
 */
#define lh_web_js_vm_program_fields(array_type)                                                    \
    array_type code;                                                                               \
    array_type consts;                                                                             \
    array_type names;                                                                              \
    array_type funcs;                                                                              \
    array_type upvals

#endif /* LH_WEB_JS_VM_PROGRAM_FIELDS_H */
