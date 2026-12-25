/**
 * @file vm.h
 * @brief A bounded, instruction-set-independent bytecode machine.
 *
 * The program and instruction-set context are borrowed. A VM has no allocator,
 * stack, graphics, OS, scheduler or fixed instruction encoding; the instruction
 * set supplies one synchronous step callback, including its own registers,
 * operands, stack and effects as needed. The runner supplies bounds, program
 * counter management, stop/fault results and a finite instruction budget.
 */

#ifndef LH_VM_H
#define LH_VM_H

#include <lh/core/bool.h>
#include <lh/core/vm/fields.h>
#include <lh/core/vm/step/cb.h>

struct lh_vm
{
    /** Members: ::lh_vm_fields. */
    lh_vm_fields(lh_byte_t, lh_usize_t);
};

/** @brief A borrowed bytecode stream and its current program counter. */
typedef struct lh_vm lh_vm_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The borrowed program bytes. */
const lh_byte_t *
lh_vm_get_data(const lh_vm_t *self);

/** @brief Store the borrowed program; caller maintains size and counter. */
lh_void
lh_vm_set_data(lh_vm_t *self, const lh_byte_t *data);

/** @brief Total size of the program in bytes. */
lh_usize_t
lh_vm_get_size(const lh_vm_t *self);

/** @brief Store the program size; caller maintains a valid counter. */
lh_void
lh_vm_set_size(lh_vm_t *self, lh_usize_t size);

/** @brief Program counter, a byte offset into the program. */
lh_usize_t
lh_vm_get_pc(const lh_vm_t *self);

/** @brief Store a counter without validation. Use try_seek for checked input. */
lh_void
lh_vm_set_pc(lh_vm_t *self, lh_usize_t pc);

/** @brief Borrow @p size bytes at @p data and start at counter zero. */
lh_void
lh_vm_init(lh_vm_t *self, const lh_byte_t *data, lh_usize_t size);

/** @brief Move to @p pc (including the end); false leaves the counter unchanged. */
lh_bool_t
lh_vm_try_seek(lh_vm_t *self, lh_usize_t pc);

/**
 * @brief Get a borrowed byte range [begin,end) within the program.
 * Returns false, without touching @p out, for invalid bounds or null data in
 * a nonempty program. An empty program may have null data.
 */
lh_bool_t
lh_vm_try_get_range(const lh_vm_t *self, lh_usize_t begin, lh_usize_t end, const lh_byte_t **out);

/**
 * @brief Execute up to @p budget instructions before @p end (exclusive).
 *
 * The current counter and end must be in the program, and the callback may
 * read only the bytes offered by the runner. A callback proposes a new
 * program-relative counter, including backward branches or end. The runner
 * rejects a counter beyond end and leaves the counter at the failing
 * instruction; it never invokes a callback at end. A callback returning
 * halt/fault may choose whether to consume its instruction by setting next_pc.
 * Effects already performed by a callback are not rolled back.
 * The byte buffer and VM must not be modified by the callback. The current
 * counter is supplied through next_pc; the VM stores it on return, not after
 * each step. Branch target instruction alignment is the ISA's responsibility.
 *
 * @return end when the counter reaches end, halt/fault from the instruction
 * set, fault on invalid bounds or callback result, budget when another step
 * would exceed the limit. A budget of zero executes nothing (returning
 * ::lh_vm_result_end if already at @p end, or ::lh_vm_result_budget otherwise).
 * The caller can resume a budget-limited run using the saved counter.
 */
lh_vm_result_t
lh_vm_run(lh_vm_t *self, lh_usize_t end, lh_vm_step_cb step, lh_ptr context, lh_usize_t budget);

LH_COMPILER_EXTERN_C_END

#endif /* LH_VM_H */
