/**
 * @file result.h
 * @brief Results of abstract loading operations.
 *
 * A failed callback never makes the backend's native error or ownership disappear.
 */

#ifndef LH_LOADER_RESULT_H
#define LH_LOADER_RESULT_H

/**
 * @brief Lifecycle result; the backend retains its own detailed error code.
 */
enum lh_loader_result
{
    lh_loader_result_ok,                /**< Completed the requested transition. */
    lh_loader_result_invalid,           /**< Invalid argument, state or backend transition. */
    lh_loader_result_busy,              /**< A callback is already running on this loader. */
    lh_loader_result_prepare_failed,    /**< Could not acquire or prepare the object. */
    lh_loader_result_activate_failed,   /**< Could not activate the prepared object. */
    lh_loader_result_deactivate_failed, /**< Could not deactivate; release was not attempted. */
    lh_loader_result_release_failed     /**< Release failed; consult actual backend ownership. */
};

/**
 * @typedef lh_loader_result_t
 * @brief Alias for the loading operation result.
 */
typedef enum lh_loader_result lh_loader_result_t;

#endif /* LH_LOADER_RESULT_H */
