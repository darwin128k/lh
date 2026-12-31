/**
 * @file menu.h
 * @brief Portable popup/context menu facade over ::lh_os_menu_backend_t:
 *        ::lh_os_menu_t.
 */

#ifndef LH_OS_MENU_H
#define LH_OS_MENU_H

#include <lh/os/menu/backend.h>
#include <lh/os/menu/fields.h>

/**
 * @struct lh_os_menu
 * @brief Non-owning handle pairing a menu backend table with its context.
 */
struct lh_os_menu
{
    /** Members: ::lh_os_menu_fields. */
    lh_os_menu_fields(lh_os_menu_backend_t, lh_ptr);
};
/** @copybrief lh_os_menu */
typedef struct lh_os_menu lh_os_menu_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Installed backend table of @p self (level 1), or ::lh_null. */
const lh_os_menu_backend_t *
lh_os_menu_get_backend(const lh_os_menu_t *self);

/** @brief Store the backend table of @p self (level 1). */
lh_void
lh_os_menu_set_backend(lh_os_menu_t *self, const lh_os_menu_backend_t *backend);

/** @brief Opaque backend context of @p self (level 1), or ::lh_null. */
lh_ptr
lh_os_menu_get_context(const lh_os_menu_t *self);

/** @brief Store the opaque backend context of @p self (level 1). */
lh_void
lh_os_menu_set_context(lh_os_menu_t *self, lh_ptr context);

/** @brief Initialize @p self with @p backend and @p context (level 2). */
lh_void
lh_os_menu_init(lh_os_menu_t *self, const lh_os_menu_backend_t *backend, lh_ptr context);

/**
 * @brief Show a modal context menu at client coordinates (@p x, @p y) of @p owner (level 2).
 *
 * Returns the selected item's `id` (`> 0`), or `0U` when dismissed or when
 * @p self has no backend or `popup` slot.
 */
lh_u32_t
lh_os_menu_popup(const lh_os_menu_t *self, struct lh_os_window *owner,
                 const lh_os_menu_item_t *items, lh_usize_t count, int x, int y);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_MENU_H */
