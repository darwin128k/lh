/**
 * @file window.h
 * @brief ::lh_ui_window_t — a styled, titled container for scene objects.
 *
 * Content objects are caller-owned children. The window draws its background,
 * border and title, then lays children out in a vertical column within the
 * content area. Children use preferred heights and stretch across the inner
 * width, subject to min/max constraints. Nest a linear or grid layout when
 * content needs weighted growth, shrink, or track alignment.
 */

#ifndef LH_UI_WINDOW_H
#define LH_UI_WINDOW_H

#include <lh/ui/window/close/cb.h>
#include <lh/ui/window/fields.h>
#include <lh/ui/scene.h>

typedef struct lh_ui_window
{
    lh_ui_window_fields(lh_ui_object_t, const char *, lh_u16_t, lh_u8_t, lh_u16_t, lh_u16_t,
                        lh_u8_t, lh_s16_t, lh_bool_t, lh_ui_window_close_cb, void *);
} lh_ui_window_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Embedded object; append content objects to it. */
lh_ui_object_t *
lh_ui_window_get_object_mut(lh_ui_window_t *self);

/** @brief Borrowed title text. */
const char *
lh_ui_window_get_title(const lh_ui_window_t *self);

/** @brief Title length in bytes. */
lh_u16_t
lh_ui_window_get_title_length(const lh_ui_window_t *self);

/** @brief Whether the title bar can move the window by pointer drag. */
lh_bool_t
lh_ui_window_is_draggable(const lh_ui_window_t *self);

/** @brief Whether the bottom-right corner can resize the window. */
lh_bool_t
lh_ui_window_is_resizable(const lh_ui_window_t *self);

/** @brief Whether a pointer currently owns a window resize gesture. */
lh_bool_t
lh_ui_window_is_resizing(const lh_ui_window_t *self);

/** @brief Minimum width enforced while resizing; defaults to one pixel. */
lh_u16_t
lh_ui_window_get_resize_minimum_width(const lh_ui_window_t *self);

/** @brief Minimum height enforced while resizing; defaults to one pixel. */
lh_u16_t
lh_ui_window_get_resize_minimum_height(const lh_ui_window_t *self);

/**
 * @brief Fill a rectangle with a colour, clipped to the bounds of the painter.
 *
 * Nothing is drawn when the rectangle is empty or lies outside the bounds of
 * the painter.
 *
 * @param painter The painter to draw with; not ::lh_null.
 * @param x       Left edge, in scene pixels.
 * @param y       Top edge, in scene pixels.
 * @param width   Width in pixels.
 * @param height  Height in pixels.
 * @param rgba    The colour, 0xRRGGBBAA.
 */
void
lh_ui_window_fill(lh_ui_painter_t *painter, lh_s32_t x, lh_s32_t y, lh_s32_t width, lh_s32_t height,
                  lh_u32_t rgba);

/**
 * @brief Add two paddings without overflowing the 16-bit range.
 *
 * @param base  The padding to start from.
 * @param extra The padding to add.
 * @return The sum, capped at 65535.
 */
lh_u16_t
lh_ui_window_add_padding(lh_u16_t base, lh_u16_t extra);

/** @brief The object of the window. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_window_get_object(const lh_ui_window_t *self);

/** @brief Store @p title_length as the title length of the window. @param self Not ::lh_null. */
void
lh_ui_window_set_title_length(lh_ui_window_t *self, lh_u16_t title_length);

/** @brief The gap of the window. @param self Not ::lh_null. */
lh_u16_t
lh_ui_window_get_gap(const lh_ui_window_t *self);

/** @brief The border width of the window. @param self Not ::lh_null. */
lh_u8_t
lh_ui_window_get_border_width(const lh_ui_window_t *self);

/** @brief Store @p border_width as the border width of the window. @param self Not ::lh_null. */
void
lh_ui_window_set_border_width(lh_ui_window_t *self, lh_u8_t border_width);

/** @brief The title height of the window. @param self Not ::lh_null. */
lh_u8_t
lh_ui_window_get_title_height(const lh_ui_window_t *self);

/** @brief Store @p title_height as the title height of the window. @param self Not ::lh_null. */
void
lh_ui_window_set_title_height(lh_ui_window_t *self, lh_u8_t title_height);

/** @brief The content padding top of the window. @param self Not ::lh_null. */
lh_u16_t
lh_ui_window_get_content_padding_top(const lh_ui_window_t *self);

/** @brief Store @p content_padding_top as the content padding top of the window. @param self Not
 * ::lh_null. */
void
lh_ui_window_set_content_padding_top(lh_ui_window_t *self, lh_u16_t content_padding_top);

/** @brief The content padding right of the window. @param self Not ::lh_null. */
lh_u16_t
lh_ui_window_get_content_padding_right(const lh_ui_window_t *self);

/** @brief Store @p content_padding_right as the content padding right of the window. @param self
 * Not ::lh_null. */
void
lh_ui_window_set_content_padding_right(lh_ui_window_t *self, lh_u16_t content_padding_right);

/** @brief The content padding bottom of the window. @param self Not ::lh_null. */
lh_u16_t
lh_ui_window_get_content_padding_bottom(const lh_ui_window_t *self);

/** @brief Store @p content_padding_bottom as the content padding bottom of the window. @param self
 * Not ::lh_null. */
void
lh_ui_window_set_content_padding_bottom(lh_ui_window_t *self, lh_u16_t content_padding_bottom);

/** @brief The content padding left of the window. @param self Not ::lh_null. */
lh_u16_t
lh_ui_window_get_content_padding_left(const lh_ui_window_t *self);

/** @brief Store @p content_padding_left as the content padding left of the window. @param self Not
 * ::lh_null. */
void
lh_ui_window_set_content_padding_left(lh_ui_window_t *self, lh_u16_t content_padding_left);

/** @brief The drag pointer id of the window. @param self Not ::lh_null. */
lh_u8_t
lh_ui_window_get_drag_pointer_id(const lh_ui_window_t *self);

/** @brief Store @p drag_pointer_id as the drag pointer id of the window. @param self Not ::lh_null.
 */
void
lh_ui_window_set_drag_pointer_id(lh_ui_window_t *self, lh_u8_t drag_pointer_id);

/** @brief The drag pointer x of the window. @param self Not ::lh_null. */
lh_s16_t
lh_ui_window_get_drag_pointer_x(const lh_ui_window_t *self);

/** @brief Store @p drag_pointer_x as the drag pointer x of the window. @param self Not ::lh_null.
 */
void
lh_ui_window_set_drag_pointer_x(lh_ui_window_t *self, lh_s16_t drag_pointer_x);

/** @brief The drag pointer y of the window. @param self Not ::lh_null. */
lh_s16_t
lh_ui_window_get_drag_pointer_y(const lh_ui_window_t *self);

/** @brief Store @p drag_pointer_y as the drag pointer y of the window. @param self Not ::lh_null.
 */
void
lh_ui_window_set_drag_pointer_y(lh_ui_window_t *self, lh_s16_t drag_pointer_y);

/** @brief The resize pointer id of the window. @param self Not ::lh_null. */
lh_u8_t
lh_ui_window_get_resize_pointer_id(const lh_ui_window_t *self);

/** @brief Store @p resize_pointer_id as the resize pointer id of the window. @param self Not
 * ::lh_null. */
void
lh_ui_window_set_resize_pointer_id(lh_ui_window_t *self, lh_u8_t resize_pointer_id);

/** @brief The resize pointer x of the window. @param self Not ::lh_null. */
lh_s16_t
lh_ui_window_get_resize_pointer_x(const lh_ui_window_t *self);

/** @brief Store @p resize_pointer_x as the resize pointer x of the window. @param self Not
 * ::lh_null. */
void
lh_ui_window_set_resize_pointer_x(lh_ui_window_t *self, lh_s16_t resize_pointer_x);

/** @brief The resize pointer y of the window. @param self Not ::lh_null. */
lh_s16_t
lh_ui_window_get_resize_pointer_y(const lh_ui_window_t *self);

/** @brief Store @p resize_pointer_y as the resize pointer y of the window. @param self Not
 * ::lh_null. */
void
lh_ui_window_set_resize_pointer_y(lh_ui_window_t *self, lh_s16_t resize_pointer_y);

/** @brief The resize start width of the window. @param self Not ::lh_null. */
lh_u16_t
lh_ui_window_get_resize_start_width(const lh_ui_window_t *self);

/** @brief Store @p resize_start_width as the resize start width of the window. @param self Not
 * ::lh_null. */
void
lh_ui_window_set_resize_start_width(lh_ui_window_t *self, lh_u16_t resize_start_width);

/** @brief The resize start height of the window. @param self Not ::lh_null. */
lh_u16_t
lh_ui_window_get_resize_start_height(const lh_ui_window_t *self);

/** @brief Store @p resize_start_height as the resize start height of the window. @param self Not
 * ::lh_null. */
void
lh_ui_window_set_resize_start_height(lh_ui_window_t *self, lh_u16_t resize_start_height);

/** @brief Store @p resize_minimum_width as the resize minimum width of the window. @param self Not
 * ::lh_null. */
void
lh_ui_window_set_resize_minimum_width(lh_ui_window_t *self, lh_u16_t resize_minimum_width);

/** @brief Store @p resize_minimum_height as the resize minimum height of the window. @param self
 * Not ::lh_null. */
void
lh_ui_window_set_resize_minimum_height(lh_ui_window_t *self, lh_u16_t resize_minimum_height);

/** @brief Whether the window is dragging. @param self Not ::lh_null. */
lh_bool_t
lh_ui_window_is_dragging(const lh_ui_window_t *self);

/** @brief Store @p dragging as the dragging of the window. @param self Not ::lh_null. */
void
lh_ui_window_set_dragging(lh_ui_window_t *self, lh_bool_t dragging);

/** @brief Store @p resizing as the resizing of the window. @param self Not ::lh_null. */
void
lh_ui_window_set_resizing(lh_ui_window_t *self, lh_bool_t resizing);

/** @brief The close callback of the window. @param self Not ::lh_null. */
lh_ui_window_close_cb
lh_ui_window_get_close_callback(const lh_ui_window_t *self);

/** @brief The close context of the window. @param self Not ::lh_null. */
void *
lh_ui_window_get_close_context(const lh_ui_window_t *self);

/** @brief Store @p close_context as the close context of the window. @param self Not ::lh_null. */
void
lh_ui_window_set_close_context(lh_ui_window_t *self, void *close_context);

/** @brief The close pointer id of the window. @param self Not ::lh_null. */
lh_u8_t
lh_ui_window_get_close_pointer_id(const lh_ui_window_t *self);

/** @brief Store @p close_pointer_id as the close pointer id of the window. @param self Not
 * ::lh_null. */
void
lh_ui_window_set_close_pointer_id(lh_ui_window_t *self, lh_u8_t close_pointer_id);

/** @brief Whether the window is close pressed. @param self Not ::lh_null. */
lh_bool_t
lh_ui_window_is_close_pressed(const lh_ui_window_t *self);

/** @brief Store @p close_pressed as the close pressed of the window. @param self Not ::lh_null. */
void
lh_ui_window_set_close_pressed(lh_ui_window_t *self, lh_bool_t close_pressed);

/** @brief Store @p title as the title of the window. @param self Not ::lh_null. */
void
lh_ui_window_set_title(lh_ui_window_t *self, const char *title);

/** @brief Store @p gap as the gap of the window. @param self Not ::lh_null. */
void
lh_ui_window_set_gap(lh_ui_window_t *self, lh_u16_t gap);

/** @brief Store @p draggable as the draggable of the window. @param self Not ::lh_null. */
void
lh_ui_window_set_draggable(lh_ui_window_t *self, lh_bool_t draggable);

/** @brief Store @p resizable as the resizable of the window. @param self Not ::lh_null. */
void
lh_ui_window_set_resizable(lh_ui_window_t *self, lh_bool_t resizable);

/** @brief Store @p close_callback as the close callback of the window. @param self Not ::lh_null.
 */
void
lh_ui_window_set_close_callback(lh_ui_window_t *self, lh_ui_window_close_cb close_callback);

/** @brief Const embedded object. */
const lh_ui_object_t *
lh_ui_window_get_object_const(const lh_ui_window_t *self);

/** @brief Enable or disable title-bar pointer dragging. New windows are draggable. */
void
lh_ui_window_change_draggable(lh_ui_window_t *self, lh_bool_t draggable);

/** @brief Enable or disable bottom-right corner resizing. New windows are fixed-size. */
void
lh_ui_window_change_resizable(lh_ui_window_t *self, lh_bool_t resizable);

/**
 * @brief Bind the optional title-bar close control.
 *
 * The callback runs on pointer release inside the control. It receives the
 * scene and window so the application can remove, hide, or otherwise handle
 * the window. The application owns the close policy; null disables the control.
 */
void
lh_ui_window_change_close_callback(lh_ui_window_t *self, lh_ui_window_close_cb callback,
                                   void *context);

/** @brief Set the minimum dimensions enforced while resizing; each is clamped to at least one. */
void
lh_ui_window_set_resize_minimum_size(lh_ui_window_t *self, lh_u16_t width, lh_u16_t height);

/**
 * @brief Arrange the content children of the window.
 *
 * @param object The window object; not ::lh_null.
 */
void
lh_ui_window_arrange(lh_ui_object_t *object);

/**
 * @brief Paint the window: its background, its border and its title.
 *
 * The painter and the bounds are borrowed; the callback draws into the given
 * bounds and does not own anything.
 *
 * @param object  The window object; not ::lh_null.
 * @param painter The painter to draw with; not ::lh_null.
 * @param bounds  The bounds of the window in scene pixels; not ::lh_null.
 * @param focused Whether the window holds the focus.
 */
void
lh_ui_window_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused);

/** @brief Replace borrowed title text; title may be null only when length is zero. */
void
lh_ui_window_change_title(lh_ui_window_t *self, const char *title, lh_u16_t length);

/** @brief Set spacing between content children. */
void
lh_ui_window_change_gap(lh_ui_window_t *self, lh_u16_t gap);

/** @brief Set additional content insets in top, right, bottom, left order. */
void
lh_ui_window_set_content_padding(lh_ui_window_t *self, lh_u16_t top, lh_u16_t right,
                                 lh_u16_t bottom, lh_u16_t left);

/**
 * @brief Start resizing @p self when the press at (@p x, @p y) lands on its resize
 *        handle in the bottom right corner.
 * @param scene      The scene.
 * @param self       The window.
 * @param pointer_id The pressing pointer.
 * @param x          Column in scene pixels.
 * @param y          Row in scene pixels.
 * @return ::lh_bool_true when the resize started.
 */
lh_bool_t
lh_ui_window_try_start_resize(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_u8_t pointer_id,
                              lh_s16_t x, lh_s16_t y);

/**
 * @brief Start moving @p self when the press at (@p x, @p y) lands on its title bar and
 *        the window is draggable.
 * @param scene      The scene.
 * @param self       The window.
 * @param pointer_id The pressing pointer.
 * @param x          Column in scene pixels.
 * @param y          Row in scene pixels.
 * @return ::lh_bool_true when the drag started.
 */
lh_bool_t
lh_ui_window_try_start_drag(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_u8_t pointer_id,
                            lh_s16_t x, lh_s16_t y);

/**
 * @brief The absolute bounds of the close control in the title bar of @p self.
 * @param scene  The scene.
 * @param self   The window.
 * @param bounds Receives them.
 * @return ::lh_bool_false when the window has no close callback or no title bar.
 */
lh_bool_t
lh_ui_window_try_get_close_bounds(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_ui_rect_t *bounds);

/** @brief Initialize a vertical content container. Bounds are copied; text and style are borrowed.
 */
void
lh_ui_window_init(lh_ui_window_t *self, const lh_ui_rect_t *bounds, const char *title,
                  lh_u16_t title_length, const lh_ui_style_t *style, lh_u8_t border_width,
                  lh_u8_t title_height, lh_u16_t gap);

/**
 * @brief Pointer handling of the close control: a press on it is held, a release on
 *        it closes the window through its close callback.
 * @param scene      The scene.
 * @param self       The window.
 * @param pointer_id The pointer.
 * @param action     What it did.
 * @param x          Column in scene pixels.
 * @param y          Row in scene pixels.
 * @return ::lh_bool_true when the close control took the event.
 */
lh_bool_t
lh_ui_window_close_pointer(lh_ui_scene_t *scene, lh_ui_window_t *self, lh_u8_t pointer_id,
                           lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

/**
 * @brief Class slot `pointer` (and `pointer_intercept`) of a window: a press on the
 *        title bar starts a drag, a move while dragging moves the window, up or
 *        cancel ends it.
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
lh_ui_window_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                     lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

/**
 * @brief Class slot `pointer` (and `pointer_intercept`) of a resizable window: a press
 *        on the resize handle starts a resize, a move while resizing follows it, the
 *        rest is ::lh_ui_window_pointer.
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
lh_ui_window_resizable_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                               lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x,
                               lh_s16_t y);

/**
 * @brief Class slot `pointer` (and `pointer_intercept`) of a window with a close
 *        control: the close control first, then the resize handle when the window
 *        resizes, then the title bar (::lh_ui_window_pointer).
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
lh_ui_window_close_pointer_route(lh_ui_scene_t *scene, lh_ui_object_t *object,
                                 lh_ui_object_t *target, lh_u8_t pointer_id,
                                 lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

LH_COMPILER_EXTERN_C_END

#endif
