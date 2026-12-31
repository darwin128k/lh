/**
 * @file system.h
 * @brief The system backend of popup/context menus: ::lh_os_menu_backend_t over
 *        `lh/os/system/menu.h`.
 *
 * Requires ::LH_LIBRARY_OPTION_OS_WINDOW.
 */

#ifndef LH_OS_MENU_BACKEND_SYSTEM_H
#define LH_OS_MENU_BACKEND_SYSTEM_H

#include <lh/config/require.h>
#include <lh/os/menu/backend.h>

lh_config_require(LH_LIBRARY_OPTION_OS_WINDOW, "lh/os/menu/backend/system.h");

LH_COMPILER_EXTERN_C_BEGIN

/** @brief `popup`: ::lh_os_system_menu_popup. */
lh_u32_t
lh_os_menu_backend_system_popup(lh_ptr context, struct lh_os_window *owner,
                                const lh_os_menu_item_t *items, lh_usize_t count, int x, int y);

/**
 * @brief Populate @p backend with the system menu slots.
 */
lh_void
lh_os_menu_backend_system_init(lh_os_menu_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_MENU_BACKEND_SYSTEM_H */
