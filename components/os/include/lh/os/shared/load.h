/**
 * @file load.h
 * @brief Native shared image adapter for the independent loading model.
 *
 * A plain shared library owns an OS reference but has no explicit
 * activation or deactivation slot.
 */

#ifndef LH_OS_SHARED_LOAD_H
#define LH_OS_SHARED_LOAD_H

#include <lh/core/loader.h>
#include <lh/os/shared.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Observe whether an image reference is held.
 * @param self Borrowed initialized image.
 * @return Prepared while a native reference is held, empty otherwise.
 */
lh_loader_state_t
lh_os_shared_load_state(const lh_self_ptr self);

/**
 * @brief Open one native image for the common model.
 * @param self Initialized closed image.
 * @param request Borrowed native path as const ::lh_fs_path_t pointer.
 * @return True when an OS reference is owned by the image.
 */
lh_bool_t
lh_os_shared_load_prepare(lh_self_ptr self, const lh_ptr request);

/**
 * @brief Give the OS reference back.
 * @param self Initialized image.
 * @return Native close result. As in the existing shared contract, the
 *         stored handle is dropped even if close fails.
 */
lh_bool_t
lh_os_shared_load_release(lh_self_ptr self);

/**
 * @brief Return the immutable mapping-only loading backend.
 * @return Borrowed static table, with both activation slots null.
 */
const lh_loader_backend_t *
lh_os_shared_load_get_backend(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_SHARED_LOAD_H */
