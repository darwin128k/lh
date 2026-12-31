/**
 * @file menu.h
 * @brief Native OS popup/context menu contract implemented by each window backend.
 *
 * Requires ::LH_LIBRARY_OPTION_OS_WINDOW.
 */

#ifndef LH_OS_SYSTEM_MENU_H
#define LH_OS_SYSTEM_MENU_H

#include <lh/config/require.h>
#include <lh/os/menu/item.h>
#include <lh/os/system/window/handle.h>

lh_config_require(LH_LIBRARY_OPTION_OS_WINDOW, "lh/os/system/menu.h");

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Show a native modal popup menu at client coordinates (@p x, @p y) of
 *        @p owner and return the selected item's `id` (`0U` when cancelled).
 */
lh_u32_t
lh_os_system_menu_popup(lh_os_system_window_handle_t owner, const lh_os_menu_item_t *items,
                        lh_usize_t count, int x, int y);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_SYSTEM_MENU_H */
