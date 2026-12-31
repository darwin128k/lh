/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_os_menu_t.
 */

#ifndef LH_OS_MENU_FIELDS_H
#define LH_OS_MENU_FIELDS_H

/**
 * @def lh_os_menu_fields(backend_type, context_type)
 * @brief Members of ::lh_os_menu_t: non-owning backend table and context.
 */
#define lh_os_menu_fields(backend_type, context_type)                                              \
    const backend_type *backend;                                                                   \
    context_type context

#endif /* LH_OS_MENU_FIELDS_H */
