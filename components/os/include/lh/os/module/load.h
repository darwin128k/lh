/**
 * @file load.h
 * @brief OS module adapter for the independent loading model.
 *
 * The adapter reports the existing module's actual image and activation
 * state, rather than storing a second copy of either.
 */

#ifndef LH_OS_MODULE_LOAD_H
#define LH_OS_MODULE_LOAD_H

#include <lh/core/loader.h>
#include <lh/os/module.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Observe image and lifecycle ownership.
 * @param self Borrowed initialized module.
 * @return Active while started or holding children; prepared for a valid open
 *         image; cleanup for an unvalidated child image; empty otherwise.
 */
lh_loader_state_t
lh_os_module_load_state(const lh_self_ptr self);

/**
 * @brief Open a child's image and resolve the owner's method-table entry.
 * @param self Fresh child with its owner already set.
 * @param request Borrowed native path as a const ::lh_fs_path_t pointer.
 * @return False on a failed open or missing entry. An unvalidated mapped image then
 *         remains in cleanup for the common model to release.
 */
lh_bool_t
lh_os_module_load_prepare(lh_self_ptr self, const lh_ptr request);

/**
 * @brief Start the prepared module.
 * @param self Prepared initialized module.
 * @return True on successful start.
 */
lh_bool_t
lh_os_module_load_activate(lh_self_ptr self);

/**
 * @brief Drain children and stop the module while its image is still mapped.
 * @param self Active initialized module.
 * @return True after synchronous stop.
 */
lh_bool_t
lh_os_module_load_deactivate(lh_self_ptr self);

/**
 * @brief Give the OS reference back and remove the method-table pointer.
 * @param self Inactive initialized module.
 * @return Native close result. The existing OS shared contract drops its
 *         handle even if that close reports failure.
 */
lh_bool_t
lh_os_module_load_release(lh_self_ptr self);

/**
 * @brief Return the immutable module loading backend.
 * @return Borrowed static table, with no particular module or OS state.
 */
const lh_loader_backend_t *
lh_os_module_load_get_backend(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_MODULE_LOAD_H */
