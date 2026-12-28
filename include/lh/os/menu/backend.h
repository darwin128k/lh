/**
 * @file backend.h
 * @brief The contract under native popup/context menus: ::lh_os_menu_backend_t.
 */

#ifndef LH_OS_MENU_BACKEND_H
#define LH_OS_MENU_BACKEND_H

#include <lh/os/menu/backend/fields.h>
#include <lh/os/menu/backend/popup/fn.h>

/**
 * @struct lh_os_menu_backend
 * @brief The slots a menu backend fills.
 */
struct lh_os_menu_backend
{
    /** Members: ::lh_os_menu_backend_fields. */
    lh_os_menu_backend_fields(lh_os_menu_backend_popup_fn);
};
/** @copybrief lh_os_menu_backend */
typedef struct lh_os_menu_backend lh_os_menu_backend_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The `popup` slot of @p self (level 1).
 */
lh_os_menu_backend_popup_fn *
lh_os_menu_backend_get_popup(const lh_os_menu_backend_t *self);

/**
 * @brief Store the `popup` slot of @p self (level 1).
 */
lh_void
lh_os_menu_backend_set_popup(lh_os_menu_backend_t *self, lh_os_menu_backend_popup_fn *fn);

/**
 * @brief Clear all slots of @p self to ::lh_null (level 2).
 */
lh_void
lh_os_menu_backend_init(lh_os_menu_backend_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_MENU_BACKEND_H */
