/**
 * @file fields.h
 * @brief Members of the borrowed bytecode execution cursor.
 */

#ifndef LH_VM_FIELDS_H
#define LH_VM_FIELDS_H

/** @brief Program bytes, byte count and program counter for ::lh_vm_t. */
#define lh_vm_fields(byte_type, size_type)                                                         \
    const byte_type *data;                                                                         \
    size_type size;                                                                                \
    size_type pc

#endif /* LH_VM_FIELDS_H */
