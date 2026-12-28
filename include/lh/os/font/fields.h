/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_os_font_t.
 */

#ifndef LH_OS_FONT_FIELDS_H
#define LH_OS_FONT_FIELDS_H

/**
 * @def lh_os_font_fields(backend_type, context_type)
 * @brief Members of ::lh_os_font_t: non-owning backend table and context.
 *
 * @param backend_type Type of the backend table (const-qualified).
 * @param context_type Opaque context pointer type.
 */
#define lh_os_font_fields(backend_type, context_type)                                              \
    const backend_type *backend;                                                                   \
    context_type context

#endif /* LH_OS_FONT_FIELDS_H */
