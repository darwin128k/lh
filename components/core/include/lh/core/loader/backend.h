/**
 * @file backend.h
 * @brief Interchangeable loading operations, independent of OS and formats.
 *
 * The host owns the table and must keep it unchanged while a loader uses it.
 */

#ifndef LH_LOADER_BACKEND_H
#define LH_LOADER_BACKEND_H

#include <lh/core/loader/state/cb.h>
#include <lh/core/loader/prepare/cb.h>
#include <lh/core/loader/action/cb.h>
#include <lh/core/loader/backend/fields.h>

/**
 * @brief Concrete acquisition, lifecycle and ownership query slots.
 */
struct lh_loader_backend
{
    /** Members: ::lh_loader_backend_fields. */
    lh_loader_backend_fields(lh_loader_state_cb, lh_loader_prepare_cb, lh_loader_action_cb);
};

/**
 * @typedef lh_loader_backend_t
 * @brief Alias for the backend operation table.
 */
typedef struct lh_loader_backend lh_loader_backend_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the state callback.
 * @param self Nonnull backend table.
 * @return Stored callback, possibly null.
 */
lh_loader_state_cb
lh_loader_backend_get_state_cb(const lh_loader_backend_t *self);

/**
 * @brief Store the state callback without validation.
 * @param self Nonnull backend table, not in use by a loader.
 * @param callback Borrowed function, possibly null.
 */
lh_void
lh_loader_backend_set_state_cb(lh_loader_backend_t *self, lh_loader_state_cb callback);

/**
 * @brief Read the prepare callback.
 * @param self Nonnull backend table.
 * @return Stored callback, possibly null.
 */
lh_loader_prepare_cb
lh_loader_backend_get_prepare_cb(const lh_loader_backend_t *self);

/**
 * @brief Store the prepare callback without validation.
 * @param self Nonnull backend table, not in use by a loader.
 * @param callback Borrowed function, possibly null.
 */
lh_void
lh_loader_backend_set_prepare_cb(lh_loader_backend_t *self, lh_loader_prepare_cb callback);

/**
 * @brief Read the activate callback.
 * @param self Nonnull backend table.
 * @return Stored callback, possibly null.
 */
lh_loader_action_cb
lh_loader_backend_get_activate_cb(const lh_loader_backend_t *self);

/**
 * @brief Store the activate callback without validation.
 * @param self Nonnull backend table, not in use by a loader.
 * @param callback Borrowed function, possibly null.
 */
lh_void
lh_loader_backend_set_activate_cb(lh_loader_backend_t *self, lh_loader_action_cb callback);

/**
 * @brief Read the deactivate callback.
 * @param self Nonnull backend table.
 * @return Stored callback, possibly null.
 */
lh_loader_action_cb
lh_loader_backend_get_deactivate_cb(const lh_loader_backend_t *self);

/**
 * @brief Store the deactivate callback without validation.
 * @param self Nonnull backend table, not in use by a loader.
 * @param callback Borrowed function, possibly null.
 */
lh_void
lh_loader_backend_set_deactivate_cb(lh_loader_backend_t *self, lh_loader_action_cb callback);

/**
 * @brief Read the release callback.
 * @param self Nonnull backend table.
 * @return Stored callback, possibly null.
 */
lh_loader_action_cb
lh_loader_backend_get_release_cb(const lh_loader_backend_t *self);

/**
 * @brief Store the release callback without validation.
 * @param self Nonnull backend table, not in use by a loader.
 * @param callback Borrowed function, possibly null.
 */
lh_void
lh_loader_backend_set_release_cb(lh_loader_backend_t *self, lh_loader_action_cb callback);

/**
 * @brief Fill a table with the supplied slots (including absent slots).
 * @param self Nonnull fresh or unused table.
 * @param state Query of actual ownership.
 * @param prepare Acquisition callback.
 * @param activate Optional activation.
 * @param deactivate Optional deactivation, paired with activate.
 * @param release Required release callback.
 */
lh_void
lh_loader_backend_init(lh_loader_backend_t *self, lh_loader_state_cb state,
                       lh_loader_prepare_cb prepare, lh_loader_action_cb activate,
                       lh_loader_action_cb deactivate, lh_loader_action_cb release);

/**
 * @brief Check whether the slots form a complete backend contract.
 * @param self Borrowed backend table, possibly null.
 * @return True when state, prepare and release are present and activation and
 *         deactivation are either both present or both absent.
 */
lh_bool_t
lh_loader_backend_is_valid(const lh_loader_backend_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_LOADER_BACKEND_H */
