/**
 * @file loader.h
 * @brief OS-independent lifecycle model for loading and unloading objects.
 *
 * The model owns transition order and rollback; the backend reports actual ownership.
 * No filesystem, executable format, symbol resolver, heap, or OS is required.
 * Operations are synchronous; callers serialize access to the backend object,
 * including when constructing a fresh model for a later operation. Never copy or move
 * an initialized loader. Callbacks do not reenter that object.
 */

#ifndef LH_LOADER_H
#define LH_LOADER_H

#include <lh/core/loader/backend.h>
#include <lh/core/loader/fields.h>
#include <lh/core/loader/result.h>

/**
 * @brief One stable abstract loader over a concrete backend object.
 */
struct lh_loader
{
    /** Members: ::lh_loader_fields. */
    lh_loader_fields(const struct lh_loader *, const lh_loader_backend_t *, lh_self_ptr, lh_bool_t);
};

/**
 * @typedef lh_loader_t
 * @brief Alias for the abstract loader.
 */
typedef struct lh_loader lh_loader_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the loader's identity value.
 * @param self Nonnull loader.
 * @return Stored value, without validating ownership.
 */
const lh_loader_t *
lh_loader_get_identity(const lh_loader_t *self);

/**
 * @brief Store the identity value; low-level bookkeeping only.
 * @param self Nonnull loader.
 * @param value New value. Caller preserves all lifecycle invariants.
 */
lh_void
lh_loader_set_identity(lh_loader_t *self, const lh_loader_t *value);

/**
 * @brief Read the loader's backend value.
 * @param self Nonnull loader.
 * @return Stored value, without validating ownership.
 */
const lh_loader_backend_t *
lh_loader_get_backend(const lh_loader_t *self);

/**
 * @brief Store the backend value; low-level bookkeeping only.
 * @param self Nonnull loader.
 * @param value New value. Caller preserves all lifecycle invariants.
 */
lh_void
lh_loader_set_backend(lh_loader_t *self, const lh_loader_backend_t *value);

/**
 * @brief Read the loader's context value.
 * @param self Nonnull loader.
 * @return Stored value, without validating ownership.
 */
lh_self_ptr
lh_loader_get_context(const lh_loader_t *self);

/**
 * @brief Store the context value; low-level bookkeeping only.
 * @param self Nonnull loader.
 * @param value New value. Caller preserves all lifecycle invariants.
 */
lh_void
lh_loader_set_context(lh_loader_t *self, lh_self_ptr value);

/**
 * @brief Read the loader's busy value.
 * @param self Nonnull loader.
 * @return Stored value, without validating ownership.
 */
lh_bool_t
lh_loader_get_busy(const lh_loader_t *self);

/**
 * @brief Store the busy value; low-level bookkeeping only.
 * @param self Nonnull loader.
 * @param value New value. Caller preserves all lifecycle invariants.
 */
lh_void
lh_loader_set_busy(lh_loader_t *self, lh_bool_t value);

/**
 * @brief Bind an abstract loader to a caller-owned backend and context.
 * Initialize fresh storage or a fully drained loader; never reinitialize a
 * live or executing loader. A fresh model may observe an already owned backend
 * object. A null backend is allowed but operations fail.
 * @param self Stable writable storage.
 * @param backend Borrowed immutable operation table, possibly null.
 * @param context Borrowed backend object (may be null if the backend permits).
 */
lh_void
lh_loader_init(lh_loader_t *self, const lh_loader_backend_t *backend, lh_self_ptr context);

/**
 * @brief Validate identity and operation slots without touching native state.
 * @param self Borrowed loader, possibly null.
 * @return True if initialized at its stable address and the table is complete.
 */
lh_bool_t
lh_loader_is_valid(const lh_loader_t *self);

/**
 * @brief Observe the current ownership phase of the backend's object.
 * @param self Borrowed loader, possibly null.
 * @return Actual phase or invalid for an invalid or copied loader.
 */
lh_loader_state_t
lh_loader_get_state(const lh_loader_t *self);

/**
 * @brief Check validity and whether an operation may enter this loader.
 * @param self Borrowed loader, possibly null.
 * @return ok, invalid or busy, without invoking any backend callback.
 */
lh_loader_result_t
lh_loader_get_entry_result(const lh_loader_t *self);

/**
 * @brief Acquire or prepare one object; no automatic cleanup.
 * Empty to prepared; failed preparation may retain cleanup ownership.
 * @param self Initialized stable loader.
 * @param request Borrowed backend-specific request, possibly null.
 * @return Explicit ::lh_loader_result_t; backend details remain with the backend.
 */
lh_loader_result_t
lh_loader_try_prepare(lh_loader_t *self, const lh_ptr request);

/**
 * @brief Checked form of ::lh_loader_try_prepare; a failure invokes the runtime check.
 * @param self Initialized stable loader.
 * @param request Borrowed backend-specific request, possibly null.
 */
lh_void
lh_loader_prepare(lh_loader_t *self, const lh_ptr request);

/**
 * @brief Activate a prepared object, or leave it prepared if activation is absent.
 * The backend must report active after a successful explicit activation.
 * @param self Initialized stable loader.
 * @return Explicit ::lh_loader_result_t; backend details remain with the backend.
 */
lh_loader_result_t
lh_loader_try_activate(lh_loader_t *self);

/**
 * @brief Checked form of ::lh_loader_try_activate; a failure invokes the runtime check.
 * @param self Initialized stable loader.
 */
lh_void
lh_loader_activate(lh_loader_t *self);

/**
 * @brief Deactivate an active object before its release.
 * Already inactive is a no-op; failed deactivation is never followed by release.
 * @param self Initialized stable loader.
 * @return Explicit ::lh_loader_result_t; backend details remain with the backend.
 */
lh_loader_result_t
lh_loader_try_deactivate(lh_loader_t *self);

/**
 * @brief Checked form of ::lh_loader_try_deactivate; a failure invokes the runtime check.
 * @param self Initialized stable loader.
 */
lh_void
lh_loader_deactivate(lh_loader_t *self);

/**
 * @brief Release a prepared or cleanup object, never an active one.
 * Empty is a no-op; an error does not imply the backend dropped ownership.
 * @param self Initialized stable loader.
 * @return Explicit ::lh_loader_result_t; backend details remain with the backend.
 */
lh_loader_result_t
lh_loader_try_release(lh_loader_t *self);

/**
 * @brief Checked form of ::lh_loader_try_release; a failure invokes the runtime check.
 * @param self Initialized stable loader.
 */
lh_void
lh_loader_release(lh_loader_t *self);

/**
 * @brief Prepare then activate if required; roll back owned resources on failure.
 * A cleanup failure takes precedence over the original failure.
 * @param self Initialized stable loader.
 * @param request Borrowed backend-specific request, possibly null.
 * @return Explicit ::lh_loader_result_t; backend details remain with the backend.
 */
lh_loader_result_t
lh_loader_try_load(lh_loader_t *self, const lh_ptr request);

/**
 * @brief Checked form of ::lh_loader_try_load; a failure invokes the runtime check.
 * @param self Initialized stable loader.
 * @param request Borrowed backend-specific request, possibly null.
 */
lh_void
lh_loader_load(lh_loader_t *self, const lh_ptr request);

/**
 * @brief Deactivate if active, then release the owned object.
 * A failed deactivation prevents release; retry uses the actual backend state.
 * @param self Initialized stable loader.
 * @return Explicit ::lh_loader_result_t; backend details remain with the backend.
 */
lh_loader_result_t
lh_loader_try_unload(lh_loader_t *self);

/**
 * @brief Checked form of ::lh_loader_try_unload; a failure invokes the runtime check.
 * @param self Initialized stable loader.
 */
lh_void
lh_loader_unload(lh_loader_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_LOADER_H */
