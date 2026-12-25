/**
 * @file cb.h
 * @brief ::lh_vm_step_cb — pointer to an ::lh_vm_step_fn.
 */

#ifndef LH_VM_STEP_CB_H
#define LH_VM_STEP_CB_H

#include <lh/core/util/ptr.h>
#include <lh/core/vm/step/fn.h>

/** @brief Pointer to an ::lh_vm_step_fn. */
#define lh_vm_step_cb lh_ptr_of(lh_vm_step_fn)

#endif /* LH_VM_STEP_CB_H */
