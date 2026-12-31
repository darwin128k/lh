/**
 * @file sqrt.h
 * @brief Whether the target has a square root instruction for `float`:
 *        ::LH_COMPILER_ARCH_HAS_FLOAT_SQRT.
 *
 * Without one, `__builtin_sqrtf` of GCC and Clang is not an instruction but a call
 * to libm's `sqrtf`. The answer is about the target the compiler builds for, so it
 * follows the flags: a Cortex-M4F built with the soft float ABI has no instruction.
 */

#ifndef LH_COMPILER_ARCH_SQRT_H
#define LH_COMPILER_ARCH_SQRT_H

#ifndef LH_COMPILER_ARCH_HAS_FLOAT_SQRT
/**
 * @def LH_COMPILER_ARCH_HAS_FLOAT_SQRT
 * @brief `1` when the compiler states such an instruction for the target, `0` otherwise.
 *
 * | Target      | Detection                                        |
 * |-------------|--------------------------------------------------|
 * | x86         | `__SSE_MATH__`                                   |
 * | ARM         | `__ARM_FP` with its single-precision bit (`0x4`) |
 * | RISC-V      | `__riscv_fsqrt`                                  |
 * | WebAssembly | `__wasm__`                                       |
 *
 * The x87 is not among them: in strict C GCC calls libm there, because the
 * instruction rounds to a wider format.
 *
 * A target that is not here gives `0`, which is always safe: the root is then
 * worked out in integers. Define it before including this header for a target the
 * table does not know.
 */
#    if defined(__SSE_MATH__)
#        define LH_COMPILER_ARCH_HAS_FLOAT_SQRT 1
#    elif defined(__ARM_FP)
#        if (__ARM_FP & 0x4)
#            define LH_COMPILER_ARCH_HAS_FLOAT_SQRT 1
#        else
#            define LH_COMPILER_ARCH_HAS_FLOAT_SQRT 0
#        endif
#    elif defined(__riscv_fsqrt) || defined(__wasm__)
#        define LH_COMPILER_ARCH_HAS_FLOAT_SQRT 1
#    else
#        define LH_COMPILER_ARCH_HAS_FLOAT_SQRT 0
#    endif
#endif /* LH_COMPILER_ARCH_HAS_FLOAT_SQRT */

#endif /* LH_COMPILER_ARCH_SQRT_H */
