/**
 * @file result.h
 * @brief Execution outcomes shared between a VM and its instruction set.
 */

#ifndef LH_VM_RESULT_H
#define LH_VM_RESULT_H

/** @brief Result of an instruction step or of a bounded VM run. */
typedef enum lh_vm_result
{
    lh_vm_result_continue, /**< Step completed; continue execution. */
    lh_vm_result_end,      /**< The selected execution range ended (runner only). */
    lh_vm_result_halt,     /**< The instruction set requested an explicit stop. */
    lh_vm_result_fault,    /**< An invalid instruction, cursor, or target. */
    lh_vm_result_budget    /**< The instruction budget was exhausted (runner only). */
} lh_vm_result_t;

#endif /* LH_VM_RESULT_H */
