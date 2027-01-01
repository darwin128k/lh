/**
 * @file fields.h
 * @brief Member fields of ::lh_os_terminal_t.
 */

#ifndef LH_OS_TERMINAL_FIELDS_H
#define LH_OS_TERMINAL_FIELDS_H

/**
 * @def lh_os_terminal_fields(handle_type, pending_type)
 * @brief The stream's handle, and the character that is cut between two calls.
 *
 * @param handle_type  ::lh_os_system_fs_file_handle_t.
 * @param pending_type ::lh_os_terminal_pending_t.
 */
#define lh_os_terminal_fields(handle_type, pending_type)                                           \
    handle_type handle;                                                                            \
    pending_type pending

#endif /* LH_OS_TERMINAL_FIELDS_H */
