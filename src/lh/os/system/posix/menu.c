/**
 * @file menu.c
 * @brief POSIX/X11 stub for `lh/os/system/menu.h`.
 */

#include <lh/os/system/menu.h>

#include <lh/core/attribute/unused.h>

lh_u32_t
lh_os_system_menu_popup(lh_os_system_window_handle_t owner, const lh_os_menu_item_t *items,
                        lh_usize_t count, int x, int y)
{
    LH_ATTRIBUTE_UNUSED(owner);
    LH_ATTRIBUTE_UNUSED(items);
    LH_ATTRIBUTE_UNUSED(count);
    LH_ATTRIBUTE_UNUSED(x);
    LH_ATTRIBUTE_UNUSED(y);
    return 0U;
}
