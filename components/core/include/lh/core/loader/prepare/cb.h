/**
 * @file cb.h
 * @brief Pointer to an abstract loader prepare function.
 */

#ifndef LH_LOADER_PREPARE_CB_H
#define LH_LOADER_PREPARE_CB_H

#include <lh/core/loader/prepare/fn.h>
#include <lh/core/util/ptr.h>

/**
 * @def lh_loader_prepare_cb
 * @brief Pointer to an ::lh_loader_prepare_fn.
 */
#define lh_loader_prepare_cb lh_ptr_of(lh_loader_prepare_fn)

#endif /* LH_LOADER_PREPARE_CB_H */
