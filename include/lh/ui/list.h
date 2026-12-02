/**
 * @file list.h
 * @brief ::lh_ui_list_t — a vertical list whose direct focusable children are rows.
 *
 * The list lays out caller-owned row objects vertically, stretches them across
 * its inner width, and uses scene focus as its selection. D-pad navigation is
 * scoped to the list and wraps among enabled, visible, focusable direct rows.
 * The selected row scrolls into view after a layout pass.
 */

#ifndef LH_UI_LIST_H
#define LH_UI_LIST_H

#include <lh/ui/list/fields.h>
#include <lh/ui/list/virtual.h>
#include <lh/ui/scroll/view.h>

typedef struct lh_ui_list
{
    lh_ui_list_fields(lh_ui_scroll_view_t, lh_ui_object_t *, LH_UI_SCENE_POINTER_CAPACITY,
                      lh_ui_list_virtual_t);
} lh_ui_list_t;

/** @brief Sentinel returned for a row that is not currently bound to an item. */
#define LH_UI_LIST_NO_ITEM 65535u

LH_COMPILER_EXTERN_C_BEGIN

const lh_ui_scroll_view_t *
lh_ui_list_get_view(const lh_ui_list_t *self);

lh_ui_scroll_view_t *
lh_ui_list_get_view_mut(lh_ui_list_t *self);

void
lh_ui_list_set_view(lh_ui_list_t *self, const lh_ui_scroll_view_t *view);

const lh_ui_object_t *
lh_ui_list_get_pointer_row(const lh_ui_list_t *self, lh_u8_t slot);

lh_ui_object_t *
lh_ui_list_get_pointer_row_mut(lh_ui_list_t *self, lh_u8_t slot);

void
lh_ui_list_set_pointer_row(lh_ui_list_t *self, lh_u8_t slot, lh_ui_object_t *row);

lh_u8_t
lh_ui_list_get_pointer_id(const lh_ui_list_t *self, lh_u8_t slot);

void
lh_ui_list_set_pointer_id(lh_ui_list_t *self, lh_u8_t slot, lh_u8_t pointer_id);

lh_bool_t
lh_ui_list_is_pointer_active(const lh_ui_list_t *self, lh_u8_t slot);

void
lh_ui_list_set_pointer_active(lh_ui_list_t *self, lh_u8_t slot, lh_bool_t active);

const lh_ui_list_virtual_t *
lh_ui_list_get_virtual_source(const lh_ui_list_t *self);

lh_ui_list_virtual_t *
lh_ui_list_get_virtual_source_mut(lh_ui_list_t *self);

/**
 * @brief Set the borrowed source pointer as a storage accessor only.
 *
 * This does not register the row pool or switch list behavior. Use
 * ::lh_ui_list_try_set_virtual_source and ::lh_ui_list_clear_virtual_source
 * to attach and detach a virtual list.
 */
void
lh_ui_list_set_virtual_source(lh_ui_list_t *self, lh_ui_list_virtual_t *source);

/** @brief Embedded object; append row objects to it. */
lh_ui_object_t *
lh_ui_list_get_object(lh_ui_list_t *self);

/** @brief Const embedded object. */
const lh_ui_object_t *
lh_ui_list_get_object_const(const lh_ui_list_t *self);

/** @brief Vertical scroll offset in pixels. */
lh_u16_t
lh_ui_list_get_scroll_offset(const lh_ui_list_t *self);

/** @brief The currently focused direct row, or null when none is selected. */
const lh_ui_object_t *
lh_ui_list_get_selected(const lh_ui_list_t *self, const lh_ui_scene_t *scene);

/** @brief Focus an ordinary direct child row; virtual lists use the index API. */
lh_bool_t
lh_ui_list_try_set_selected(lh_ui_list_t *self, lh_ui_scene_t *scene, lh_ui_object_t *row);

/** @brief Initialize a vertical list with a gap between its rows. */
void
lh_ui_list_init(lh_ui_list_t *self, const lh_ui_rect_t *bounds, lh_u16_t gap);

/**
 * @brief Use a caller-owned pool of attached rows for a fixed-height item model.
 *
 * @p rows must contain distinct direct children of the list and each row must
 * be focusable, visible, and enabled. The binding callback must preserve those
 * interaction flags. The pool must hold the visible rows, a focused row that
 * may scroll outside the viewport, and rows held by active pointers. Size the
 * pool for the largest viewport the list will use. Its minimum size is
 * ceil(view height / (row height + gap)) +
 * ::LH_UI_SCENE_POINTER_CAPACITY + 2. @p indices has @p row_capacity entries
 * and is caller-owned storage for the item index currently bound to each row.
 * Keep the @p rows and @p indices arrays valid while the source is attached.
 * @p source is caller-owned optional state and must outlive the virtual list.
 * While attached, the list's direct children must remain exactly this pool.
 * Clear the source before changing the child set or releasing the borrowed
 * arrays/state; then register the new pool before the next layout or input.
 * The callback populates a row only when it is assigned a different item.
 * Rows beyond the item's count are hidden. The list stores no item data and
 * never allocates memory.
 *
 * Virtual lists support up to 65535 items, but scrolling shares the generic
 * view's 32767-pixel offset limit. Items beyond that reachable content do not
 * become focusable. Use ordinary child rows when each item needs independent
 * size, state, or lifetime.
 *
 * @return ::lh_bool_true when the pool is valid and registered as the virtual source.
 */
lh_bool_t
lh_ui_list_try_set_virtual_source(lh_ui_list_t *self, lh_ui_list_virtual_t *source,
                                  lh_ui_object_t *const *rows, lh_u16_t *indices,
                                  lh_u8_t row_capacity, lh_u16_t item_count, lh_u16_t row_height,
                                  lh_ui_list_bind_cb bind, void *context);
/** @brief Detach the source, show its rows as ordinary children, and relayout. */
void
lh_ui_list_clear_virtual_source(lh_ui_list_t *self);

/** @brief Rebind currently visible rows after the caller changed model data. */
void
lh_ui_list_refresh_items(lh_ui_list_t *self);

/** @brief Update model length and rebind the visible row pool. */
void
lh_ui_list_set_item_count(lh_ui_list_t *self, lh_u16_t item_count);

/** @brief Number of model items, or zero when the list is object-backed. */
lh_u16_t
lh_ui_list_get_item_count(const lh_ui_list_t *self);

/** @brief Item index currently shown by @p row, or ::LH_UI_LIST_NO_ITEM. */
lh_u16_t
lh_ui_list_get_item_index(const lh_ui_list_t *self, const lh_ui_object_t *row);

/** @brief Scroll to and focus a virtual item by its model index. */
lh_bool_t
lh_ui_list_try_set_selected_index(lh_ui_list_t *self, lh_ui_scene_t *scene, lh_u16_t item_index);

/** @brief Set the row gap. */
void
lh_ui_list_set_gap(lh_ui_list_t *self, lh_u16_t gap);

/** @brief Set inner spacing in top, right, bottom, left order. */
void
lh_ui_list_set_padding(lh_ui_list_t *self, lh_u16_t top, lh_u16_t right, lh_u16_t bottom,
                       lh_u16_t left);
/** @brief Scroll content by a pixel delta; clamp to the laid-out content. */
void
lh_ui_list_scroll_by(lh_ui_list_t *self, lh_s16_t delta);

/**
 * @brief The slot that tracks a pointer of the list.
 *
 * @param self       Not ::lh_null.
 * @param pointer_id Identifier of the pointer.
 * @return The slot index, or ::LH_UI_SCENE_POINTER_CAPACITY when the pointer
 *         is not tracked.
 */
lh_u8_t
lh_ui_list_get_pointer_slot(const lh_ui_list_t *self, lh_u8_t pointer_id);

/**
 * @brief An unused slot of the list.
 *
 * @param self Not ::lh_null.
 * @return The slot index, or ::LH_UI_SCENE_POINTER_CAPACITY when every slot is
 *         taken.
 */
lh_u8_t
lh_ui_list_find_free_pointer_slot(const lh_ui_list_t *self);

/**
 * @brief Arrange the rows of the list.
 *
 * @param object The list object; not ::lh_null.
 */
void
lh_ui_list_arrange(lh_ui_object_t *object);

/**
 * @brief The row of the list that holds an object.
 *
 * @param self   Not ::lh_null.
 * @param target The object to look for; may be ::lh_null.
 * @return The direct child row, or ::lh_null when the object is not in the list.
 */
lh_ui_object_t *
lh_ui_list_get_row(const lh_ui_list_t *self, const lh_ui_object_t *target);

/**
 * @brief Activate a row, when the row is enabled.
 *
 * @param row The row to activate; not ::lh_null.
 */
void
lh_ui_list_activate_row(lh_ui_object_t *row);

/**
 * @brief The pointer handler of the list: track the row and activate it on release.
 *
 * The handler belongs to the class of the list. It remembers the row under the
 * pointer and activates it when the pointer is released over the same row.
 *
 * @param scene      The scene of the list; not ::lh_null.
 * @param object     The list object; not ::lh_null.
 * @param target     The object under the pointer; may be ::lh_null.
 * @param pointer_id Identifier of the pointer.
 * @param action     What the pointer did.
 * @param x          Pointer position in scene pixels.
 * @param y          Pointer position in scene pixels.
 * @return ::lh_bool_true when the list took the event; ::lh_bool_false when it did not.
 */
lh_bool_t
lh_ui_list_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                   lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);
/**
 * @brief Whether an object can be a row of the list.
 *
 * A row is focusable, visible and enabled.
 *
 * @param row Not ::lh_null.
 * @return ::lh_bool_true when the object can be a row.
 */
lh_bool_t
lh_ui_list_is_row(const lh_ui_object_t *row);

/**
 * @brief The focus handler of the list: the next or the previous row.
 *
 * The handler belongs to the class of the list. It skips the rows that cannot
 * take the focus and wraps at the ends of the list.
 *
 * @param scope   The list object; not ::lh_null.
 * @param focused The focused object; may be ::lh_null.
 * @param direction The semantic direction pressed by the user.
 * @return The row to focus, or ::lh_null when the list has no row at all.
 */
lh_ui_object_t *
lh_ui_list_move_focus(lh_ui_object_t *scope, const lh_ui_object_t *focused, lh_u8_t direction);

LH_COMPILER_EXTERN_C_END

#endif
