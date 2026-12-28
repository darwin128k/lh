/**
 * @file backend.h
 * @brief The contract under file/folder dialogs: ::lh_os_dialog_backend_t.
 *
 * What ::lh_os_dialog_t needs from below, as a table of calls: open file,
 * save file, and open folder. On desktop operating systems the system backend
 * (`lh/os/dialog/backend/system.h`) fills it with AppKit (`NSOpenPanel` /
 * `NSSavePanel`), Win32 (`GetOpenFileNameW` / `GetSaveFileNameW` /
 * `SHBrowseForFolderW`), or POSIX. On an embedded board without native OS
 * dialogs a host can plug in a custom picker (e.g. over `lh_ui_list_t` and a
 * modal `lh_os_window_t`), or leave slots ::lh_null.
 */

#ifndef LH_OS_DIALOG_BACKEND_H
#define LH_OS_DIALOG_BACKEND_H

#include <lh/os/dialog/backend/fields.h>
#include <lh/os/dialog/backend/message/fn.h>
#include <lh/os/dialog/backend/open_file/fn.h>
#include <lh/os/dialog/backend/open_folder/fn.h>
#include <lh/os/dialog/backend/save_file/fn.h>

/**
 * @struct lh_os_dialog_backend
 * @brief The slots a dialog backend fills.
 */
struct lh_os_dialog_backend
{
    /** Members: ::lh_os_dialog_backend_fields. */
    lh_os_dialog_backend_fields(lh_os_dialog_backend_open_file_fn,
                                lh_os_dialog_backend_save_file_fn,
                                lh_os_dialog_backend_open_folder_fn,
                                lh_os_dialog_backend_message_fn);
};

/** @copybrief lh_os_dialog_backend */
typedef struct lh_os_dialog_backend lh_os_dialog_backend_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The `open_file` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @return The call, or ::lh_null when not provided.
 */
lh_os_dialog_backend_open_file_fn *
lh_os_dialog_backend_get_open_file(const lh_os_dialog_backend_t *self);

/**
 * @brief Store the `open_file` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @param fn   The call, or ::lh_null when not provided.
 */
lh_void
lh_os_dialog_backend_set_open_file(lh_os_dialog_backend_t *self,
                                   lh_os_dialog_backend_open_file_fn *fn);

/**
 * @brief The `save_file` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @return The call, or ::lh_null when not provided.
 */
lh_os_dialog_backend_save_file_fn *
lh_os_dialog_backend_get_save_file(const lh_os_dialog_backend_t *self);

/**
 * @brief Store the `save_file` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @param fn   The call, or ::lh_null when not provided.
 */
lh_void
lh_os_dialog_backend_set_save_file(lh_os_dialog_backend_t *self,
                                   lh_os_dialog_backend_save_file_fn *fn);

/**
 * @brief The `open_folder` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @return The call, or ::lh_null when not provided.
 */
lh_os_dialog_backend_open_folder_fn *
lh_os_dialog_backend_get_open_folder(const lh_os_dialog_backend_t *self);

/**
 * @brief Store the `open_folder` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @param fn   The call, or ::lh_null when not provided.
 */
lh_void
lh_os_dialog_backend_set_open_folder(lh_os_dialog_backend_t *self,
                                     lh_os_dialog_backend_open_folder_fn *fn);

/**
 * @brief The `message` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @return The call, or ::lh_null when not provided.
 */
lh_os_dialog_backend_message_fn *
lh_os_dialog_backend_get_message(const lh_os_dialog_backend_t *self);

/**
 * @brief Store the `message` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @param fn   The call, or ::lh_null when not provided.
 */
lh_void
lh_os_dialog_backend_set_message(lh_os_dialog_backend_t *self, lh_os_dialog_backend_message_fn *fn);

/**
 * @brief Clear all slots of @p self to ::lh_null (level 2).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 */
lh_void
lh_os_dialog_backend_init(lh_os_dialog_backend_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_DIALOG_BACKEND_H */
