/**
 * @file cb.h
 * @brief Pointer to an abstract loader action function.
 */

#ifndef LH_LOADER_ACTION_CB_H
#define LH_LOADER_ACTION_CB_H

#include <lh/core/loader/action/fn.h>
#include <lh/core/util/ptr.h>

/**
 * @def lh_loader_action_cb
 * @brief Pointer to an ::lh_loader_action_fn.
 */
#define lh_loader_action_cb lh_ptr_of(lh_loader_action_fn)

#endif /* LH_LOADER_ACTION_CB_H */
