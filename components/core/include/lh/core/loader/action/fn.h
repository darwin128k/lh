/**
 * @file fn.h
 * @brief Action operation for the loader backend.
 */

#ifndef LH_LOADER_ACTION_FN_H
#define LH_LOADER_ACTION_FN_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/self.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_loader_action_fn
 * @brief Execute one lifecycle operation on the backend's own object.
 * @param self Borrowed backend context, null if not needed.
 * @return True when the operation completes; false on backend failure.
 *         The state callback reports which ownership remains.
 */
typedef lh_bool_t(lh_loader_action_fn)(lh_self_ptr self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_LOADER_ACTION_FN_H */
