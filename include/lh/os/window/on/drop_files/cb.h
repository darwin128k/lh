/**
 * @file cb.h
 * @brief Pointer to ::lh_os_window_on_drop_files_fn.
 */

#ifndef LH_OS_WINDOW_ON_DROP_FILES_CB_H
#define LH_OS_WINDOW_ON_DROP_FILES_CB_H

#include <lh/core/util/ptr.h>
#include <lh/os/window/on/drop_files/fn.h>

/**
 * @def lh_os_window_on_drop_files_cb
 * @brief Pointer to ::lh_os_window_on_drop_files_fn.
 */
#define lh_os_window_on_drop_files_cb lh_ptr_of(lh_os_window_on_drop_files_fn)

#endif /* LH_OS_WINDOW_ON_DROP_FILES_CB_H */
