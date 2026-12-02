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
#define LH_UI_LIST_NO_ITEM LH_U16_T_MAX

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

/**
 * @brief Activate a row, when the row is enabled.
 *
 * @param row The row to activate; not ::lh_null.
 */
void
lh_ui_list_activate_row(lh_ui_object_t *row);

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
 * @brief Class slot `layout` of a list: lays out its scroll view
 *        (::lh_ui_scroll_view_apply). @param object The list's object.
 */
void
lh_ui_list_arrange_object(lh_ui_object_t *object);

/** @brief The pointer active of the list. @param self Not ::lh_null. */
const lh_u8_t *
lh_ui_list_get_pointer_active(const lh_ui_list_t *self);

/** @brief The pointer active of the list, to change in place. @param self Not ::lh_null. */
lh_u8_t *
lh_ui_list_get_pointer_active_mut(lh_ui_list_t *self);

lh_bool_t
lh_ui_list_is_pointer_active(const lh_ui_list_t *self, lh_u8_t slot);

void
lh_ui_list_set_pointer_active(lh_ui_list_t *self, lh_u8_t slot, lh_bool_t active);

/** @brief Embedded object; append row objects to it. */
lh_ui_object_t *
lh_ui_list_get_object_mut(lh_ui_list_t *self);

/** @brief Const embedded object. */
const lh_ui_object_t *
lh_ui_list_get_object_const(const lh_ui_list_t *self);

/** @brief Vertical scroll offset in pixels. */
lh_u16_t
lh_ui_list_get_scroll_offset(const lh_ui_list_t *self);

/** @brief Set the row gap. */
void
lh_ui_list_set_gap(lh_ui_list_t *self, lh_u16_t gap);

/** @brief Set inner spacing in top, right, bottom, left order. */
void
lh_ui_list_set_padding(lh_ui_list_t *self, lh_u16_t top, lh_u16_t right, lh_u16_t bottom,
                       lh_u16_t left);

/**
 * @brief Class slot `focus_move` of a list: up and down move the focus to the
 *        previous or next visible row, and stop at the ends.
 * @param scope     The list's object.
 * @param focused   The focused object inside it.
 * @param direction ::LH_UI_INPUT_UP, `_DOWN`, `_LEFT` or `_RIGHT`.
 * @return The row to focus, or ::lh_null to let the scene decide.
 */
lh_ui_object_t *
lh_ui_list_move_focus_object(lh_ui_object_t *scope, const lh_ui_object_t *focused,
                             lh_u8_t direction);

/** @brief Focus an ordinary direct child row; virtual lists use the index API. */
lh_bool_t
lh_ui_list_try_set_selected(lh_ui_list_t *self, lh_ui_scene_t *scene, lh_ui_object_t *row);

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
 * @brief The row of the list that holds an object.
 *
 * @param self   Not ::lh_null.
 * @param target The object to look for; may be ::lh_null.
 * @return The direct child row, or ::lh_null when the object is not in the list.
 */
lh_ui_object_t *
lh_ui_list_get_row(const lh_ui_list_t *self, const lh_ui_object_t *target);

/** @brief The currently focused direct row, or null when none is selected. */
const lh_ui_object_t *
lh_ui_list_get_selected(const lh_ui_list_t *self, const lh_ui_scene_t *scene);

/**
 * @brief Class slot `pointer` of a list: a press selects the row under the pointer and
 *        lets its scroll view drag the content.
 * @param scene      The scene dispatching the event.
 * @param object     The object this slot is called on.
 * @param target     The object under the pointer.
 * @param pointer_id The pointer.
 * @param action     What the pointer did.
 * @param x          Pointer column in scene pixels.
 * @param y          Pointer row in scene pixels.
 * @return ::lh_bool_true when the event was taken.
 */
lh_bool_t
lh_ui_list_pointer_object(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                          lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x,
                          lh_s16_t y);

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

/** @brief Scroll content by a pixel delta; clamp to the laid-out content. */
void
lh_ui_list_scroll_by(lh_ui_list_t *self, lh_s16_t delta);

/**
 * @brief Arrange the rows of the list.
 *
 * @param object The list object; not ::lh_null.
 */
void
lh_ui_list_arrange(lh_ui_object_t *object);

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

/**
 * @brief The pool slot of @p row in the virtual list of @p self, or 0 for a list
 *        with no virtual source.
 * @param self The list.
 * @param row  A pooled row.
 */
lh_u8_t
lh_ui_list_get_virtual_slot(const lh_ui_list_t *self, const lh_ui_object_t *row);

/**
 * @brief The pooled row showing item @p item_index, or ::lh_null when no row shows it.
 * @param self       The list.
 * @param item_index The item.
 */
lh_ui_object_t *
lh_ui_list_virtual_find_row(const lh_ui_list_t *self, lh_u16_t item_index);

/**
 * @brief Scroll so item @p item_index is in view and lay the rows out again.
 * @param self       The list.
 * @param item_index The item.
 * @return The row showing it, or ::lh_null.
 */
lh_ui_object_t *
lh_ui_list_virtual_reveal(lh_ui_list_t *self, lh_u16_t item_index);

/**
 * @brief Class slot `focus_child` of a list: a focused row of a virtual list selects
 *        its item and is revealed; a plain list does what its scroll view does
 *        (::lh_ui_scroll_view_focus_child).
 * @param scope   The list's object.
 * @param focused The object that got the focus.
 */
void
lh_ui_list_focus_child(lh_ui_object_t *scope, lh_ui_object_t *focused);

/**
 * @brief The height all items of the virtual list take, rows and gaps, below
 *        @p padding_top; 0 for no items.
 * @param self        The list.
 * @param padding_top The top padding of the view.
 */
lh_u16_t
lh_ui_list_get_virtual_extent(const lh_ui_list_t *self, lh_u16_t padding_top);

/**
 * @brief Whether @p row must keep its item while the list scrolls: it holds the
 *        focus on the selected item, or a pointer is pressed on it.
 * @param self The list.
 * @param row  A pooled row.
 */
lh_bool_t
lh_ui_list_virtual_row_is_pinned(const lh_ui_list_t *self, const lh_ui_object_t *row);

/**
 * @brief The item a pinned @p row keeps (::lh_ui_list_virtual_row_is_pinned).
 * @param self The list.
 * @param row  A pooled row.
 */
lh_u16_t
lh_ui_list_get_virtual_pinned_index(const lh_ui_list_t *self, const lh_ui_object_t *row);

/**
 * @brief Whether item @p item_index is held by a pinned row, so no other row may take
 *        it.
 * @param self       The list.
 * @param item_index The item.
 */
lh_bool_t
lh_ui_list_virtual_item_is_pinned(const lh_ui_list_t *self, lh_u16_t item_index);

/**
 * @brief Give pool slot @p slot item @p item_index: bind it through the list's bind
 *        callback and place it at its row.
 * @param self        The list.
 * @param slot        The pool slot.
 * @param item_index  The item.
 * @param padding_top The top padding of the view.
 * @param stride      Row height plus gap.
 * @return ::lh_bool_false for an item past the end.
 */
lh_bool_t
lh_ui_list_virtual_assign(lh_ui_list_t *self, lh_u8_t slot, lh_u16_t item_index,
                          lh_u16_t padding_top, lh_u32_t stride);

/**
 * @brief Lay out the pooled rows of the virtual list for the current scroll: the
 *        items in view are bound to the free rows, pinned rows keep theirs.
 * @param self The list.
 */
void
lh_ui_list_arrange_virtual(lh_ui_list_t *self);

LH_COMPILER_EXTERN_C_END

#endif
