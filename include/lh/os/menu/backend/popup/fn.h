/**
 * @file fn.h
 * @brief Function type ::lh_os_menu_backend_popup_fn.
 */

#ifndef LH_OS_MENU_BACKEND_POPUP_FN_H
#define LH_OS_MENU_BACKEND_POPUP_FN_H

#include <lh/core/ptr.h>
#include <lh/os/menu/item.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_menu_backend_popup_fn
 * @brief Show a modal context menu at client coordinates (@p x, @p y) of @p owner.
 *
 * @param context Backend-owned context pointer.
 * @param owner   Optional owner window (may be ::lh_null).
 * @param items   Array of @p count menu items.
 * @param count   Number of items in @p items.
 * @param x       Client X coordinate where the menu opens.
 * @param y       Client Y coordinate where the menu opens.
 * @return The selected item's `id` (`> 0`), or `0U` when dismissed or unavailable.
 */
typedef lh_u32_t(lh_os_menu_backend_popup_fn)(lh_ptr context, struct lh_os_window *owner,
                                              const lh_os_menu_item_t *items, lh_usize_t count,
                                              int x, int y);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_MENU_BACKEND_POPUP_FN_H */
