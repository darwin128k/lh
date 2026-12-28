/**
 * @file system.c
 * @brief Implementation of `lh/os/menu/backend/system.h`.
 */

#include <lh/os/menu/backend/system.h>

#include <lh/core/attribute/unused.h>
#include <lh/os/system/menu.h>
#include <lh/os/window/backend/system.h>

lh_u32_t
lh_os_menu_backend_system_popup(lh_ptr context, struct lh_os_window *owner,
                                const lh_os_menu_item_t *items, lh_usize_t count, int x, int y)
{
    LH_ATTRIBUTE_UNUSED(context);

    lh_os_system_window_handle_t handle = LH_OS_SYSTEM_WINDOW_HANDLE_INVALID;

    if (lh_null_ne(owner))
    {
        handle = lh_os_window_backend_system_get_handle(owner);
    }
    return lh_os_system_menu_popup(handle, items, count, x, y);
}

lh_void
lh_os_menu_backend_system_init(lh_os_menu_backend_t *backend)
{
    lh_os_menu_backend_init(backend);
    lh_os_menu_backend_set_popup(backend, lh_os_menu_backend_system_popup);
}
