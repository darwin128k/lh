/**
 * @file terminal.h
 * @brief Backend-private: what `errno` says about a read or a write of a terminal.
 */

#ifndef LH_SRC_OS_SYSTEM_POSIX_TERMINAL_H
#define LH_SRC_OS_SYSTEM_POSIX_TERMINAL_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>

LH_COMPILER_EXTERN_C_BEGIN

/** Whether a signal ended the call that gave @p result before anything was done. */
lh_bool_t
lh_os_system_terminal_is_interrupted(lh_ssize_t result);

/** @p result, or ::LH_OS_RESULT_PENDING when a non-blocking stream is not ready. */
lh_ssize_t
lh_os_system_terminal_get_result(lh_ssize_t result);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_POSIX_TERMINAL_H */
