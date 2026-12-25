/**
 * @file fn.h
 * @brief Instruction-set callback for the platform-independent VM.
 *
 * The callback owns the interpretation of one instruction and its effects;
 * the runner owns the bounded byte stream, program counter and step budget.
 */

#ifndef LH_VM_STEP_FN_H
#define LH_VM_STEP_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>
#include <lh/core/ptr.h>
#include <lh/core/vm/result.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Decode and execute one instruction from @p instruction.
 *
 * @param context Borrowed instruction-set state (may be null if not needed).
 * @param instruction Current byte; only @p remaining bytes may be read.
 * @param remaining Bytes from this instruction to the active exclusive end.
 * @param next_pc Initially the current program counter, in program-relative
 *                bytes. Set it to the next instruction or a branch target.
 * @return continue, halt or fault. The runner validates the proposed counter;
 *         end and budget are runner results, not valid callback results.
 */
typedef lh_vm_result_t(lh_vm_step_fn)(lh_ptr context, const lh_byte_t *instruction,
                                      lh_usize_t remaining, lh_usize_t *next_pc);

LH_COMPILER_EXTERN_C_END

#endif /* LH_VM_STEP_FN_H */
