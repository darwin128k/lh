/**
 * @file view.h
 * @brief ::lh_ui_scroll_view_t — a clipped child container with configurable axis.
 */

#ifndef LH_UI_SCROLL_VIEW_H
#define LH_UI_SCROLL_VIEW_H

#include <lh/ui/linear/layout.h>
#include <lh/ui/scene.h>
#include <lh/ui/scroll/view/fields.h>

/** @brief The scroll view: a layout, a scroll offset and the pointer state. */
typedef struct lh_ui_scroll_view
{
    lh_ui_scroll_view_fields(lh_ui_linear_layout_t, lh_u16_t, lh_s16_t,
                             LH_UI_SCENE_POINTER_CAPACITY);
} lh_ui_scroll_view_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The current scroll offset, in pixels. @param self Not ::lh_null. */
lh_u16_t
lh_ui_scroll_view_get_offset(const lh_ui_scroll_view_t *self);

/**
 * @brief The extent of the content along the scroll axis, in pixels.
 *
 * The extent is measured by the last layout pass: it is the distance from the
 * start of the content to the far end of the last child, without the offset of
 * the view. Run the scene layout after the children, their bounds, or the
 * view's layout settings change before reading this value.
 *
 * @param self Not ::lh_null.
 * @return The extent in pixels; 0 when the content is empty.
 */
lh_u16_t
lh_ui_scroll_view_get_content_extent(const lh_ui_scroll_view_t *self);

/** @brief The layout of the scroll view. @param self Not ::lh_null. */
const lh_ui_linear_layout_t *
lh_ui_scroll_view_get_layout(const lh_ui_scroll_view_t *self);

/** @brief The layout of the scroll view, to change in place. @param self Not ::lh_null. */
lh_ui_linear_layout_t *
lh_ui_scroll_view_get_layout_mut(lh_ui_scroll_view_t *self);

/** @brief Store @p scroll_offset as the scroll offset of the scroll view. @param self Not
 * ::lh_null. */
void
lh_ui_scroll_view_set_scroll_offset(lh_ui_scroll_view_t *self, lh_u16_t scroll_offset);

/** @brief The pointer start x of the scroll view. @param self Not ::lh_null. */
const lh_s16_t *
lh_ui_scroll_view_get_pointer_start_x(const lh_ui_scroll_view_t *self);

/** @brief The pointer start x of the scroll view, to change in place. @param self Not ::lh_null. */
lh_s16_t *
lh_ui_scroll_view_get_pointer_start_x_mut(lh_ui_scroll_view_t *self);

/** @brief The pointer start y of the scroll view. @param self Not ::lh_null. */
const lh_s16_t *
lh_ui_scroll_view_get_pointer_start_y(const lh_ui_scroll_view_t *self);

/** @brief The pointer start y of the scroll view, to change in place. @param self Not ::lh_null. */
lh_s16_t *
lh_ui_scroll_view_get_pointer_start_y_mut(lh_ui_scroll_view_t *self);

/** @brief The pointer last position of the scroll view. @param self Not ::lh_null. */
const lh_s16_t *
lh_ui_scroll_view_get_pointer_last_position(const lh_ui_scroll_view_t *self);

/** @brief The pointer last position of the scroll view, to change in place. @param self Not
 * ::lh_null. */
lh_s16_t *
lh_ui_scroll_view_get_pointer_last_position_mut(lh_ui_scroll_view_t *self);

/** @brief The pointer ids of the scroll view. @param self Not ::lh_null. */
const lh_u8_t *
lh_ui_scroll_view_get_pointer_ids(const lh_ui_scroll_view_t *self);

/** @brief The pointer ids of the scroll view, to change in place. @param self Not ::lh_null. */
lh_u8_t *
lh_ui_scroll_view_get_pointer_ids_mut(lh_ui_scroll_view_t *self);

/** @brief The pointer active of the scroll view. @param self Not ::lh_null. */
const lh_u8_t *
lh_ui_scroll_view_get_pointer_active(const lh_ui_scroll_view_t *self);

/** @brief The pointer active of the scroll view, to change in place. @param self Not ::lh_null. */
lh_u8_t *
lh_ui_scroll_view_get_pointer_active_mut(lh_ui_scroll_view_t *self);

/** @brief The pointer dragging of the scroll view. @param self Not ::lh_null. */
const lh_u8_t *
lh_ui_scroll_view_get_pointer_dragging(const lh_ui_scroll_view_t *self);

/** @brief The pointer dragging of the scroll view, to change in place. @param self Not ::lh_null.
 */
lh_u8_t *
lh_ui_scroll_view_get_pointer_dragging_mut(lh_ui_scroll_view_t *self);

/** @brief Store @p content_extent as the content extent of the scroll view. @param self Not
 * ::lh_null. */
void
lh_ui_scroll_view_set_content_extent(lh_ui_scroll_view_t *self, lh_u16_t content_extent);

/** @brief The object of the view, mutable. @param self Not ::lh_null. */
lh_ui_object_t *
lh_ui_scroll_view_get_object_mut(lh_ui_scroll_view_t *self);

/** @brief The object of the view. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_scroll_view_get_object_const(const lh_ui_scroll_view_t *self);

/** @brief The axis the view scrolls along. @param self Not ::lh_null. */
lh_ui_layout_direction_t
lh_ui_scroll_view_get_direction(const lh_ui_scroll_view_t *self);

/** @brief Gap and content padding used by the embedded layout. */
lh_u16_t
lh_ui_scroll_view_get_gap(const lh_ui_scroll_view_t *self);

void
lh_ui_scroll_view_get_padding(const lh_ui_scroll_view_t *self, lh_u16_t *top, lh_u16_t *right,
                              lh_u16_t *bottom, lh_u16_t *left);

/**
 * @brief Set the space between the children.
 *
 * Run the scene layout before scrolling or reading the content extent after
 * changing this setting.
 *
 * @param self Not ::lh_null.
 * @param gap  Space between the children, in pixels.
 */
void
lh_ui_scroll_view_set_gap(lh_ui_scroll_view_t *self, lh_u16_t gap);

/**
 * @brief Set the space around the children.
 *
 * Run the scene layout before scrolling or reading the content extent after
 * changing this setting.
 *
 * @param self   Not ::lh_null.
 * @param top    Space above the children, in pixels.
 * @param right  Space right of the children, in pixels.
 * @param bottom Space below the children, in pixels.
 * @param left   Space left of the children, in pixels.
 */
void
lh_ui_scroll_view_set_padding(lh_ui_scroll_view_t *self, lh_u16_t top, lh_u16_t right,
                              lh_u16_t bottom, lh_u16_t left);

/**
 * @brief The slot that tracks a pointer of the view.
 *
 * @param self       Not ::lh_null.
 * @param pointer_id Identifier of the pointer.
 * @return The slot index, or ::LH_UI_SCENE_POINTER_CAPACITY when the pointer
 *         is not tracked.
 */
lh_u8_t
lh_ui_scroll_view_get_pointer_slot(const lh_ui_scroll_view_t *self, lh_u8_t pointer_id);

/**
 * @brief An unused slot of the view.
 *
 * @param self Not ::lh_null.
 * @return The slot index, or ::LH_UI_SCENE_POINTER_CAPACITY when every slot is
 *         taken.
 */
lh_u8_t
lh_ui_scroll_view_find_free_pointer_slot(const lh_ui_scroll_view_t *self);

/**
 * @brief Whether the pointer @p pointer_id drags the view.
 *
 * @param self       Not ::lh_null.
 * @param pointer_id Identifier of the pointer.
 * @return ::lh_bool_true when the pointer drags the view.
 */
lh_bool_t
lh_ui_scroll_view_is_dragging(const lh_ui_scroll_view_t *self, lh_u8_t pointer_id);

/**
 * @brief Prepare an empty view: no children, no offset.
 *
 * @param self   Not ::lh_null.
 * @param bounds Initial local bounds; not ::lh_null.
 * @param gap    Space between the children, in pixels.
 */
void
lh_ui_scroll_view_init(lh_ui_scroll_view_t *self, const lh_ui_rect_t *bounds, lh_u16_t gap);

/**
 * @brief The largest scroll offset the view may take, in pixels.
 *
 * The extent of the content is measured by the last layout pass, so the answer
 * does not depend on the current view translation: child bounds remain in
 * content coordinates. Run the layout of
 * the scene after the children, their bounds, or the view's layout settings
 * change, before using this value to scroll.
 *
 * @param self Not ::lh_null.
 * @return The offset in pixels, never above 32767; 0 when the content is
 *         empty.
 */
lh_u16_t
lh_ui_scroll_view_get_max_offset(const lh_ui_scroll_view_t *self);

/**
 * @brief Shift the children of @p self by the scroll offset along its axis, so they
 *        paint where the scroll puts them. @param self Not ::lh_null.
 */
void
lh_ui_scroll_view_sync_children_offset(lh_ui_scroll_view_t *self);

/**
 * @brief Lay out the children and apply the current content translation.
 *
 * Call it after the children changed. The extent of the content is measured
 * here. Child bounds remain in content coordinates; the scene applies the
 * view's translation when it composes, clips, hit-tests, or invalidates them.
 *
 * @param self Not ::lh_null.
 */
void
lh_ui_scroll_view_apply(lh_ui_scroll_view_t *self);

/**
 * @brief Set the content endpoint for a custom virtual layout.
 *
 * The extent follows the same convention as ::lh_ui_scroll_view_apply: it is
 * the child endpoint from the start of the content, before trailing padding.
 * The scroll offset is clamped and the child translation is synchronized.
 *
 * @param self Not ::lh_null.
 * @param extent Content endpoint in pixels.
 */
void
lh_ui_scroll_view_change_content_extent(lh_ui_scroll_view_t *self, lh_u16_t extent);

/**
 * @brief Scroll by @p delta pixels; the offset stays inside the content.
 *
 * Child bounds stay in content coordinates and the view translates them while
 * composing; a scroll does not lay the content out again. Run the layout of the
 * scene after the children, their bounds, or the view's layout settings change.
 *
 * @param self  Not ::lh_null.
 * @param delta Pixels to scroll; a negative delta scrolls back.
 */
void
lh_ui_scroll_view_scroll_by(lh_ui_scroll_view_t *self, lh_s16_t delta);

/**
 * @brief Scroll so that @p child is visible.
 *
 * Child bounds stay in content coordinates and the view translates them while
 * composing; a scroll does not lay the content out again. Run the layout of the
 * scene after the children, their bounds, or the view's layout settings change.
 *
 * @param self  Not ::lh_null.
 * @param child The child to show; not ::lh_null.
 */
void
lh_ui_scroll_view_ensure_visible(lh_ui_scroll_view_t *self, const lh_ui_object_t *child);

/**
 * @brief Whether a pointer drags the view instead of touching a child.
 *
 * The pointer drags the view when it moved further along the scroll axis than
 * across it and the view can still scroll that way.
 *
 * @param self       Not ::lh_null.
 * @param pointer_id Identifier of the pointer.
 * @param x          Pointer position in scene pixels.
 * @param y          Pointer position in scene pixels.
 * @return ::lh_bool_true when the view takes the drag.
 */
lh_bool_t
lh_ui_scroll_view_should_intercept(const lh_ui_scroll_view_t *self, lh_u8_t pointer_id, lh_s16_t x,
                                   lh_s16_t y);

/** @brief Arrange children, using a caller-computed content endpoint. */
void
lh_ui_scroll_view_apply_with_extent(lh_ui_scroll_view_t *self, lh_u16_t extent);

/**
 * @brief Set the axis the view scrolls along; the offset goes back to zero.
 *
 * @param self      Not ::lh_null.
 * @param direction The axis.
 */
void
lh_ui_scroll_view_set_direction(lh_ui_scroll_view_t *self, lh_ui_layout_direction_t direction);

/**
 * @brief Let the view answer a pointer event: scroll it, or drag it.
 *
 * @param self       Not ::lh_null.
 * @param scene      The scene of the view; not ::lh_null.
 * @param target     The object under the pointer; may be ::lh_null.
 * @param action     What the pointer did.
 * @param pointer_id Identifier of the pointer.
 * @param x          Pointer position in scene pixels.
 * @param y          Pointer position in scene pixels.
 * @return ::lh_bool_true when the view took the event; ::lh_bool_false when it did not.
 */
lh_bool_t
lh_ui_scroll_view_try_handle_pointer(lh_ui_scroll_view_t *self, lh_ui_scene_t *scene,
                                     lh_ui_object_t *target, lh_ui_pointer_action_t action,
                                     lh_u8_t pointer_id, lh_s16_t x, lh_s16_t y);

/**
 * @brief Arrange children in content coordinates and sync the view translation.
 *
 * @param object The view object; not ::lh_null.
 */
void
lh_ui_scroll_view_arrange_object(lh_ui_object_t *object);

/**
 * @brief The focus handler of the view: scroll the focused child into view.
 *
 * @param scope   The view object; not ::lh_null.
 * @param focused The focused child; may be ::lh_null.
 */
void
lh_ui_scroll_view_focus_child(lh_ui_object_t *scope, lh_ui_object_t *focused);

/**
 * @brief The pointer handler of the view: scroll it, or drag it.
 *
 * The handler belongs to the class of the view. It forwards the event to
 * ::lh_ui_scroll_view_try_handle_pointer.
 *
 * @param scene      The scene of the view; not ::lh_null.
 * @param object     The view object; not ::lh_null.
 * @param target     The object under the pointer; may be ::lh_null.
 * @param pointer_id Identifier of the pointer.
 * @param action     What the pointer did.
 * @param x          Pointer position in scene pixels.
 * @param y          Pointer position in scene pixels.
 * @return ::lh_bool_true when the view took the event; ::lh_bool_false when it did not.
 */
lh_bool_t
lh_ui_scroll_view_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                          lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x,
                          lh_s16_t y);

/**
 * @brief The pointer interceptor of the view: take the drag from a child.
 *
 * The interceptor belongs to the class of the view. It takes the pointer when
 * the drag starts and hands it back when the pointer is released.
 *
 * @param scene      The scene of the view; not ::lh_null.
 * @param object     The view object; not ::lh_null.
 * @param target     The object under the pointer; may be ::lh_null.
 * @param pointer_id Identifier of the pointer.
 * @param action     What the pointer did.
 * @param x          Pointer position in scene pixels.
 * @param y          Pointer position in scene pixels.
 * @return ::lh_bool_true when the view took the pointer; ::lh_bool_false when it did not.
 */
lh_bool_t
lh_ui_scroll_view_pointer_intercept(lh_ui_scene_t *scene, lh_ui_object_t *object,
                                    lh_ui_object_t *target, lh_u8_t pointer_id,
                                    lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

LH_COMPILER_EXTERN_C_END

#endif
