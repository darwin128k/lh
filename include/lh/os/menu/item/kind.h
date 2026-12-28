/**
 * @file kind.h
 * @brief Kinds of menu entries in ::lh_os_menu_item_t: ::lh_os_menu_item_kind_t.
 */

#ifndef LH_OS_MENU_ITEM_KIND_H
#define LH_OS_MENU_ITEM_KIND_H

/**
 * @enum lh_os_menu_item_kind
 * @brief Role of a single entry in a native menu.
 */
typedef enum lh_os_menu_item_kind
{
    /** Clickable command item. */
    lh_os_menu_item_kind_action = 0,
    /** Horizontal divider line. */
    lh_os_menu_item_kind_separator = 1,
    /** Toggleable item that can display a checkmark. */
    lh_os_menu_item_kind_check = 2
} lh_os_menu_item_kind_t; /**< Menu item kind. */

#endif /* LH_OS_MENU_ITEM_KIND_H */
