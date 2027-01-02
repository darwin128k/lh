/**
 * @file fn.h
 * @brief Prepare operation for the loader backend.
 */

#ifndef LH_LOADER_PREPARE_FN_H
#define LH_LOADER_PREPARE_FN_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/self.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_loader_prepare_fn
 * @brief Acquire or prepare one object from a backend-specific borrowed request.
 * @param self Borrowed backend context, null if not needed.
 * @param request Backend-specific input for this call, possibly null.
 * @return True when the backend reports prepared. False leaves empty or
 *         cleanup (or prepared if a usable object is still owned). An unusable
 *         acquired object must report cleanup.
 */
typedef lh_bool_t(lh_loader_prepare_fn)(lh_self_ptr self, const lh_ptr request);

LH_COMPILER_EXTERN_C_END

#endif /* LH_LOADER_PREPARE_FN_H */
