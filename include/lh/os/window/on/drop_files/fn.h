/**
 * @file fn.h
 * @brief File-drop notify function type for ::lh_os_window_t.
 *
 * Not a pointer type by itself. ::lh_os_window_on_drop_files_cb is the pointer.
 */

#ifndef LH_OS_WINDOW_ON_DROP_FILES_FN_H
#define LH_OS_WINDOW_ON_DROP_FILES_FN_H

#include <lh/core/ptr.h>
#include <lh/core/str/view.h>

struct lh_os_window;

/**
 * @typedef lh_os_window_on_drop_files_fn
 * @brief Called when files are dragged and dropped onto @p self.
 *
 * @param self    The window.
 * @param paths   Array of @p count UTF-8 file paths (valid for the duration of the call).
 * @param count   Number of dropped paths.
 * @param context Caller-supplied context.
 */
typedef lh_void(lh_os_window_on_drop_files_fn)(struct lh_os_window *self, const lh_str_view_t *paths,
                                               lh_usize_t count, lh_ptr context);

#endif /* LH_OS_WINDOW_ON_DROP_FILES_FN_H */
