/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_os_clipboard_backend_t.
 */

#ifndef LH_OS_CLIPBOARD_BACKEND_FIELDS_H
#define LH_OS_CLIPBOARD_BACKEND_FIELDS_H

/**
 * @def lh_os_clipboard_backend_fields(has_text_fn, get_text_fn, set_text_fn)
 * @brief The slots of the clipboard contract: one pointer per call.
 *
 * Each parameter is a function type; the members are pointers to it. The
 * backend's context is held beside the table in ::lh_os_clipboard_t and
 * passed into every call.
 *
 * @param has_text_fn ::lh_os_clipboard_backend_has_text_fn.
 * @param get_text_fn ::lh_os_clipboard_backend_get_text_fn.
 * @param set_text_fn ::lh_os_clipboard_backend_set_text_fn.
 */
#define lh_os_clipboard_backend_fields(has_text_fn, get_text_fn, set_text_fn)                      \
    has_text_fn *has_text;                                                                         \
    get_text_fn *get_text;                                                                         \
    set_text_fn *set_text

#endif /* LH_OS_CLIPBOARD_BACKEND_FIELDS_H */
