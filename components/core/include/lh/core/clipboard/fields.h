/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_clipboard_t.
 */

#ifndef LH_CLIPBOARD_FIELDS_H
#define LH_CLIPBOARD_FIELDS_H

/**
 * @def lh_clipboard_fields(backend_type, ptr_type)
 * @brief Non-owning backend table and context pointer of ::lh_clipboard_t.
 *
 * @param backend_type ::lh_clipboard_backend_t.
 * @param ptr_type     ::lh_ptr.
 */
#define lh_clipboard_fields(backend_type, ptr_type)                                                \
    const backend_type *backend;                                                                   \
    ptr_type context

#endif /* LH_CLIPBOARD_FIELDS_H */
