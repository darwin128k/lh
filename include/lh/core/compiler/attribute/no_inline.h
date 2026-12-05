/**
 * @file no_inline.h
 * @brief Compiler-portable no-inline attribute macro.
 *
 * Provides ::LH_COMPILER_ATTRIBUTE_NO_INLINE — a single macro that forbids
 * the compiler from inlining a function into its callers.
 *
 * Useful when a hot fast path checks a common condition and delegates a rare,
 * register-heavy fallback (such as nearest-colour distance search) to a
 * separate function: keeping the fallback out-of-line avoids spilling its
 * callee-saved registers in the fast-path prologue.
 */

#ifndef LH_COMPILER_ATTRIBUTE_NO_INLINE_H
#define LH_COMPILER_ATTRIBUTE_NO_INLINE_H

#include <lh/core/compiler/type.h>

/**
 * @def LH_COMPILER_ATTRIBUTE_NO_INLINE
 * @brief Prevent the compiler from inlining the decorated function.
 *
 * Expands to the appropriate compiler-specific annotation:
 *
 * | Compiler    | Expansion                    |
 * |-------------|------------------------------|
 * | GCC / Clang | `__attribute__((noinline))`  |
 * | MSVC        | `__declspec(noinline)`       |
 *
 * Example usage:
 * @code{.c}
 * LH_COMPILER_ATTRIBUTE_NO_INLINE
 * void slow_path(int x);
 * @endcode
 */
#if (LH_COMPILER_TYPE_IS_GCC_LIKE)
#    define LH_COMPILER_ATTRIBUTE_NO_INLINE __attribute__((noinline))

#elif (LH_COMPILER_TYPE == LH_COMPILER_TYPE_MSVC)
#    define LH_COMPILER_ATTRIBUTE_NO_INLINE __declspec(noinline)

#else
#    error "Compiler does not support a no-inline attribute"
#endif

#endif /* LH_COMPILER_ATTRIBUTE_NO_INLINE_H */
