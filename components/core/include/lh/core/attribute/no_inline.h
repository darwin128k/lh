/**
 * @file no_inline.h
 * @brief Library alias: forbid the compiler from inlining a function.
 *
 * ::LH_ATTRIBUTE_NO_INLINE is the `lh` naming layer; it expands like
 * ::LH_COMPILER_ATTRIBUTE_NO_INLINE — see that macro for per-compiler
 * spelling and when to reach for it (keeping cold, register-heavy fallbacks
 * out of a hot fast path's prologue).
 */

#ifndef LH_ATTRIBUTE_NO_INLINE_H
#define LH_ATTRIBUTE_NO_INLINE_H

#include <lh/core/compiler/attribute/no_inline.h>

/**
 * @def LH_ATTRIBUTE_NO_INLINE
 * @brief Prevent inlining of the decorated function at its call sites.
 *
 * @see LH_COMPILER_ATTRIBUTE_NO_INLINE
 */
#define LH_ATTRIBUTE_NO_INLINE LH_COMPILER_ATTRIBUTE_NO_INLINE

#endif /* LH_ATTRIBUTE_NO_INLINE_H */
