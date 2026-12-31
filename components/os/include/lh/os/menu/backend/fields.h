/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_os_menu_backend_t.
 */

#ifndef LH_OS_MENU_BACKEND_FIELDS_H
#define LH_OS_MENU_BACKEND_FIELDS_H

/**
 * @def lh_os_menu_backend_fields(popup_fn)
 * @brief The slots of the menu contract: one pointer per call.
 */
#define lh_os_menu_backend_fields(popup_fn) popup_fn *popup

#endif /* LH_OS_MENU_BACKEND_FIELDS_H */
