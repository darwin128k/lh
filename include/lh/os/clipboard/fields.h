/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_os_clipboard_t.
 */

#ifndef LH_OS_CLIPBOARD_FIELDS_H
#define LH_OS_CLIPBOARD_FIELDS_H

/**
 * @def lh_os_clipboard_fields(backend_type, ptr_type)
 * @brief Non-owning backend table and context pointer of ::lh_os_clipboard_t.
 *
 * @param backend_type ::lh_os_clipboard_backend_t.
 * @param ptr_type     ::lh_ptr.
 */
#define lh_os_clipboard_fields(backend_type, ptr_type)                                             \
    const backend_type *backend;                                                                   \
    ptr_type context

#endif /* LH_OS_CLIPBOARD_FIELDS_H */
