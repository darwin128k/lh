/**
 * @file set.h
 * @brief OS-independent model of counted references to arbitrary objects.
 *
 * Each caller-owned token represents one live reference to a nonnull object
 * identity. Counts are derived from exact token membership, not duplicated
 * mutable counters. No heap, callbacks or OS are required. The set does not
 * own objects or destroy them; callers permit destruction only after all
 * references are released. Serialize operations and access against teardown.
 */

#ifndef LH_REF_SET_H
#define LH_REF_SET_H

#include <lh/core/list.h>
#include <lh/core/ref/set/fields.h>
#include <lh/core/ref/set/ref.h>

/**
 * @struct lh_ref_set
 * @brief Stable caller-owned collection of live references.
 */
struct lh_ref_set
{
    /** Members: ::lh_ref_set_fields. */
    lh_ref_set_fields(const struct lh_ref_set *, lh_list_t);
};

/**
 * @typedef lh_ref_set_t
 * @brief Alias for a reference set.
 */
typedef struct lh_ref_set lh_ref_set_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the stored identity.
 * @param self Nonnull set.
 * @return Stored identity without validation.
 */
const lh_ref_set_t *
lh_ref_set_get_identity(const lh_ref_set_t *self);

/**
 * @brief Set the stored identity; initialization bookkeeping only.
 * @param self Nonnull set.
 * @param identity Stable set address.
 */
lh_void
lh_ref_set_set_identity(lh_ref_set_t *self, const lh_ref_set_t *identity);

/**
 * @brief Access the borrowed list of tokens.
 * @param self Nonnull set.
 * @return Borrowed list for the set's lifetime.
 */
const lh_list_t *
lh_ref_set_get_list(const lh_ref_set_t *self);

/**
 * @brief Access the mutable list for reference bookkeeping.
 * @param self Nonnull set.
 * @return Borrowed list; caller preserves membership.
 */
lh_list_t *
lh_ref_set_get_list_mut(lh_ref_set_t *self);

/**
 * @brief Initialize fresh or fully drained stable storage.
 * Never reinitialize a set containing live references, or copy or move it.
 * @param self Writable set at its stable address.
 */
lh_void
lh_ref_set_init(lh_ref_set_t *self);

/**
 * @brief Check stable identity before using the list.
 * @param self Borrowed set or null.
 * @return True for an initialized, noncopied set.
 */
lh_bool_t
lh_ref_set_is_valid(const lh_ref_set_t *self);

/**
 * @brief Acquire one reference to a live, nonnull object.
 * @param self Initialized reference set.
 * @param key Borrowed stable object identity, kept alive through release.
 * @param ref Stable zero-initialized or released token.
 * @return True if acquired, false without changes on invalid or occupied input.
 */
lh_bool_t
lh_ref_set_try_acquire(lh_ref_set_t *self, const lh_ptr key, lh_ref_set_ref_t *ref);

/**
 * @brief Checked form of ::lh_ref_set_try_acquire.
 * @param self Initialized set.
 * @param key Live object identity.
 * @param ref Stable empty token.
 */
lh_void
lh_ref_set_acquire(lh_ref_set_t *self, const lh_ptr key, lh_ref_set_ref_t *ref);

/**
 * @brief Count exact live tokens for one object, or all objects when key is null.
 * This walks the live list, so no additional count can diverge from ownership.
 * @param self Initialized set.
 * @param key Object identity, or null to count all tokens.
 * @return Number of live references. Invalid set returns zero; validate first
 *         when using the count to decide destruction.
 */
lh_usize_t
lh_ref_set_get_count(const lh_ref_set_t *self, const lh_ptr key);

/**
 * @brief Test whether at least one reference names the key.
 * @param self Initialized set.
 * @param key Object identity, or null for any object.
 * @return True if referenced, or false for an invalid or empty set.
 *         Validate the set before using this result to decide destruction.
 */
lh_bool_t
lh_ref_set_has_refs(const lh_ref_set_t *self, const lh_ptr key);

LH_COMPILER_EXTERN_C_END

#endif /* LH_REF_SET_H */
