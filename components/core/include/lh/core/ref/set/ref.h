/**
 * @file ref.h
 * @brief Exact reference token, owned by its caller rather than the referenced object.
 *
 * Start with zero-initialized storage. Keep its address stable until release.
 * A copied live token cannot release the original reference. The token never
 * destroys the referenced object, and the caller serializes access.
 */

#ifndef LH_REF_SET_REF_H
#define LH_REF_SET_REF_H

#include <lh/core/list/node.h>
#include <lh/core/ref/set/ref/fields.h>

struct lh_ref_set;

/**
 * @struct lh_ref_set_ref
 * @brief Stable reference token.
 */
struct lh_ref_set_ref
{
    /** Members: ::lh_ref_set_ref_fields. */
    lh_ref_set_ref_fields(struct lh_ref_set *, const lh_ptr, lh_list_node_t);
};

/**
 * @typedef lh_ref_set_ref_t
 * @brief Alias for one reference token.
 */
typedef struct lh_ref_set_ref lh_ref_set_ref_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the recorded owner, without validating membership.
 * @param self Nonnull token.
 * @return Borrowed set pointer, or null when empty.
 */
struct lh_ref_set *
lh_ref_set_ref_get_owner(const lh_ref_set_ref_t *self);

/**
 * @brief Set the recorded owner; low-level bookkeeping only.
 * @param self Nonnull token.
 * @param owner New borrowed owner; caller preserves list membership.
 */
lh_void
lh_ref_set_ref_set_owner(lh_ref_set_ref_t *self, struct lh_ref_set *owner);

/**
 * @brief Read the recorded object identity without validating membership.
 * @param self Nonnull token.
 * @return Borrowed identity, or null when empty.
 */
const lh_ptr
lh_ref_set_ref_get_key(const lh_ref_set_ref_t *self);

/**
 * @brief Store the identity; low-level bookkeeping only.
 * @param self Nonnull token.
 * @param key Borrowed object identity.
 */
lh_void
lh_ref_set_ref_set_key(lh_ref_set_ref_t *self, const lh_ptr key);

/**
 * @brief Access the embedded list node without validating membership.
 * @param self Nonnull token.
 * @return Borrowed node, valid for the token's lifetime.
 */
const lh_list_node_t *
lh_ref_set_ref_get_node(const lh_ref_set_ref_t *self);

/**
 * @brief Access the mutable embedded node for reference-set bookkeeping.
 * @param self Nonnull token.
 * @return Borrowed node; caller preserves ownership invariants.
 */
lh_list_node_t *
lh_ref_set_ref_get_node_mut(lh_ref_set_ref_t *self);

/**
 * @brief Test whether this exact token is still tracked.
 * @param self Borrowed token or null.
 * @return True only for a live reference; copied tokens are rejected.
 */
lh_bool_t
lh_ref_set_ref_is_live(const lh_ref_set_ref_t *self);

/**
 * @brief Read the referenced object while the exact token remains live.
 * @param self Borrowed token or null.
 * @return Borrowed object identity, or null for an empty or copied token.
 */
const lh_ptr
lh_ref_set_ref_get_target(const lh_ref_set_ref_t *self);

/**
 * @brief Release an exact reference without destroying its object.
 * @param self Stable initialized token or null.
 * @return True if released or already empty, false for null or a copied token.
 */
lh_bool_t
lh_ref_set_ref_try_release(lh_ref_set_ref_t *self);

/**
 * @brief Checked form of ::lh_ref_set_ref_try_release.
 * @param self Stable initialized token.
 */
lh_void
lh_ref_set_ref_release(lh_ref_set_ref_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_REF_SET_REF_H */
