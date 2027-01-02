/**
 * @file fn.h
 * @brief State operation for the loader backend.
 */

#ifndef LH_LOADER_STATE_FN_H
#define LH_LOADER_STATE_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/loader/state.h>
#include <lh/core/self.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_loader_state_fn
 * @brief Report actual backend ownership.
 * @param self Borrowed backend context, null if not needed.
 * @return Actual state; the observation must not change it or reenter the loader.
 */
typedef lh_loader_state_t(lh_loader_state_fn)(const lh_self_ptr self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_LOADER_STATE_FN_H */
