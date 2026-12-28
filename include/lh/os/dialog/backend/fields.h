/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_os_dialog_backend_t.
 */

#ifndef LH_OS_DIALOG_BACKEND_FIELDS_H
#define LH_OS_DIALOG_BACKEND_FIELDS_H

/**
 * @def lh_os_dialog_backend_fields(open_file_fn, save_file_fn, open_folder_fn, message_fn)
 * @brief The slots of the dialog contract: one pointer per call.
 *
 * @param open_file_fn   ::lh_os_dialog_backend_open_file_fn.
 * @param save_file_fn   ::lh_os_dialog_backend_save_file_fn.
 * @param open_folder_fn ::lh_os_dialog_backend_open_folder_fn.
 * @param message_fn     ::lh_os_dialog_backend_message_fn.
 */
#define lh_os_dialog_backend_fields(open_file_fn, save_file_fn, open_folder_fn, message_fn)        \
    open_file_fn *open_file;                                                                       \
    save_file_fn *save_file;                                                                       \
    open_folder_fn *open_folder;                                                                   \
    message_fn *message

#endif /* LH_OS_DIALOG_BACKEND_FIELDS_H */
