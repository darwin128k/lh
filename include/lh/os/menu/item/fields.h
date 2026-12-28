/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_os_menu_item_t.
 */

#ifndef LH_OS_MENU_ITEM_FIELDS_H
#define LH_OS_MENU_ITEM_FIELDS_H

#include <lh/core/bool.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/str/view.h>
#include <lh/os/menu/item/kind.h>

/**
 * @def lh_os_menu_item_fields
 * @brief Members of ::lh_os_menu_item_t.
 */
#define lh_os_menu_item_fields                                                                     \
    lh_u32_t id;                                                                                   \
    lh_os_menu_item_kind_t kind;                                                                   \
    lh_str_view_t label;                                                                           \
    lh_bool_t enabled;                                                                             \
    lh_bool_t checked

#endif /* LH_OS_MENU_ITEM_FIELDS_H */
