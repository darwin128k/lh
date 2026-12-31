/**
 * @file item.h
 * @brief One entry in a native menu: ::lh_os_menu_item_t.
 */

#ifndef LH_OS_MENU_ITEM_H
#define LH_OS_MENU_ITEM_H

#include <lh/os/menu/item/fields.h>

/**
 * @struct lh_os_menu_item
 * @brief Descriptor for one item in ::lh_os_menu_popup.
 */
struct lh_os_menu_item
{
    /** Members: ::lh_os_menu_item_fields. */
    lh_os_menu_item_fields;
};
/** @copybrief lh_os_menu_item */
typedef struct lh_os_menu_item lh_os_menu_item_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Initialize an action item with @p id, @p label, and @p enabled.
 */
lh_void
lh_os_menu_item_init(lh_os_menu_item_t *self, lh_u32_t id, lh_str_view_t label, lh_bool_t enabled);

/**
 * @brief Initialize a horizontal separator item.
 */
lh_void
lh_os_menu_item_init_separator(lh_os_menu_item_t *self);

/**
 * @brief Initialize a checkable item with @p id, @p label, @p checked, and @p enabled.
 */
lh_void
lh_os_menu_item_init_check(lh_os_menu_item_t *self, lh_u32_t id, lh_str_view_t label,
                           lh_bool_t checked, lh_bool_t enabled);

/** @brief Command identifier returned by ::lh_os_menu_popup (level 1). */
lh_u32_t
lh_os_menu_item_get_id(const lh_os_menu_item_t *self);

/** @brief Kind of this item (level 1). */
lh_os_menu_item_kind_t
lh_os_menu_item_get_kind(const lh_os_menu_item_t *self);

/** @brief UTF-8 label view (level 1). */
lh_str_view_t
lh_os_menu_item_get_label(const lh_os_menu_item_t *self);

/** @brief Whether this item is interactive (level 1). */
lh_bool_t
lh_os_menu_item_is_enabled(const lh_os_menu_item_t *self);

/** @brief Whether this check item is marked (level 1). */
lh_bool_t
lh_os_menu_item_is_checked(const lh_os_menu_item_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_MENU_ITEM_H */
