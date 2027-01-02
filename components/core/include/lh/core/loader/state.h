/**
 * @file state.h
 * @brief Ownership phases of an abstract loader.
 *
 * A backend reports its actual ownership, not the format of its object.
 */

#ifndef LH_LOADER_STATE_H
#define LH_LOADER_STATE_H

/**
 * @brief Actual ownership reported by a concrete loading backend.
 */
enum lh_loader_state
{
    lh_loader_state_empty,    /**< No owned object. */
    lh_loader_state_prepared, /**< Owned and available, not explicitly active. */
    lh_loader_state_active,   /**< Explicit lifecycle activation is live. */
    lh_loader_state_cleanup,  /**< Owned but unusable; only release is permitted. */
    lh_loader_state_invalid   /**< No valid state or backend contract. */
};

/**
 * @typedef lh_loader_state_t
 * @brief Alias for the ownership phase.
 */
typedef enum lh_loader_state lh_loader_state_t;

#endif /* LH_LOADER_STATE_H */
