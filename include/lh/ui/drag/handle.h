/**
 * @file handle.h
 * @brief ::lh_ui_drag_handle_t — a part that moves another object when it is dragged.
 *
 * A drag handle is a box (`lh/ui/box.h`) whose children fill it
 * (::lh_ui_box_arrange_fill): a window's title bar is a handle holding a row of a
 * label and a close button, and its target is the window. A press on the handle
 * itself (or on a child that takes no pointer, such as a label) starts a drag; a
 * move then shifts the target by as much as the pointer moved, and up or cancel
 * ends it. A press on a child that takes the pointer itself, such as a button, is
 * left to that child. The target is the caller's and outlives the handle's use of
 * it; a handle with no target takes no press.
 */

#ifndef LH_UI_DRAG_HANDLE_H
#define LH_UI_DRAG_HANDLE_H

#include <lh/ui/drag/handle/fields.h>
#include <lh/ui/scene.h>

typedef struct lh_ui_drag_handle
{
    lh_ui_drag_handle_fields(lh_ui_object_t, lh_ui_object_t *, lh_s16_t, lh_u8_t, lh_bool_t);
} lh_ui_drag_handle_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The handle's object, to attach to a parent. @param self Not checked. */
lh_ui_object_t *
lh_ui_drag_handle_get_object_mut(lh_ui_drag_handle_t *self);

/** @brief The handle's object, read-only. @param self Not checked. */
const lh_ui_object_t *
lh_ui_drag_handle_get_object(const lh_ui_drag_handle_t *self);

/** @brief The object a drag moves, or ::lh_null. @param self Not checked. */
lh_ui_object_t *
lh_ui_drag_handle_get_target_mut(const lh_ui_drag_handle_t *self);

/** @brief Store @p target as the object a drag moves. @param self Not checked. */
void
lh_ui_drag_handle_set_target(lh_ui_drag_handle_t *self, lh_ui_object_t *target);

/** @brief The column the pointer was at when the target was last moved. */
lh_s16_t
lh_ui_drag_handle_get_pointer_x(const lh_ui_drag_handle_t *self);

/** @brief Store the column the pointer was last at. @param self Not checked. */
void
lh_ui_drag_handle_set_pointer_x(lh_ui_drag_handle_t *self, lh_s16_t pointer_x);

/** @brief The row the pointer was at when the target was last moved. */
lh_s16_t
lh_ui_drag_handle_get_pointer_y(const lh_ui_drag_handle_t *self);

/** @brief Store the row the pointer was last at. @param self Not checked. */
void
lh_ui_drag_handle_set_pointer_y(lh_ui_drag_handle_t *self, lh_s16_t pointer_y);

/** @brief The pointer that drags, meaningful while ::lh_ui_drag_handle_is_dragging. */
lh_u8_t
lh_ui_drag_handle_get_pointer_id(const lh_ui_drag_handle_t *self);

/** @brief Store the pointer that drags. @param self Not checked. */
void
lh_ui_drag_handle_set_pointer_id(lh_ui_drag_handle_t *self, lh_u8_t pointer_id);

/** @brief Whether a pointer is dragging the target. @param self Not checked. */
lh_bool_t
lh_ui_drag_handle_is_dragging(const lh_ui_drag_handle_t *self);

/** @brief Store whether a pointer is dragging. @param self Not checked. */
void
lh_ui_drag_handle_set_dragging(lh_ui_drag_handle_t *self, lh_bool_t dragging);

/**
 * @brief Move the target by (@p dx, @p dy) within its parent, each coordinate
 *        stopping at the ends of the 16-bit range (::lh_ui_object_set_layout_bounds).
 * @param self Not checked; its target is not ::lh_null.
 * @param dx   Columns to the right (negative: to the left).
 * @param dy   Rows down (negative: up).
 */
void
lh_ui_drag_handle_move_target(lh_ui_drag_handle_t *self, lh_s32_t dx, lh_s32_t dy);

/**
 * @brief Initialize a handle at @p bounds that moves @p target, not dragging.
 * @param self   Not checked.
 * @param bounds Its bounds; copied.
 * @param target The object to move, or ::lh_null for none yet.
 */
void
lh_ui_drag_handle_init(lh_ui_drag_handle_t *self, const lh_math_rect_t *bounds,
                       lh_ui_object_t *target);

/**
 * @brief Class slot `pointer` of a handle: a press on the handle itself starts a
 *        drag, a move of that pointer moves the target, up or cancel ends it.
 * @param scene      The scene dispatching the event.
 * @param object     The handle's object.
 * @param target     The object under the pointer: the handle, or a child that
 *                   passed the event up.
 * @param pointer_id The pointer.
 * @param action     What it did.
 * @param x          Column in scene pixels.
 * @param y          Row in scene pixels.
 * @return ::lh_bool_true when the handle took the event (and, on a press, holds
 *         the pointer).
 */
lh_bool_t
lh_ui_drag_handle_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                          lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x,
                          lh_s16_t y);

LH_COMPILER_EXTERN_C_END

#endif
