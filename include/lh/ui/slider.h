/**
 * @file slider.h
 * @brief ::lh_ui_slider_t — a focusable range control for keys, touch and mouse.
 *
 * Range values and callback context are owned by the caller. The scene routes
 * directional input to a focused slider and captures pointers while dragging.
 */

#ifndef LH_UI_SLIDER_H
#define LH_UI_SLIDER_H

#include <lh/ui/scene.h>
#include <lh/ui/slider/changed/cb.h>
#include <lh/ui/slider/fields.h>

typedef struct lh_ui_slider
{
    lh_ui_slider_fields(lh_ui_object_t, lh_ui_slider_changed_cb, void *, lh_u16_t, lh_bool_t,
                        lh_u8_t);
} lh_ui_slider_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_ui_object_t *
lh_ui_slider_get_object_mut(lh_ui_slider_t *self);

lh_u16_t
lh_ui_slider_get_minimum(const lh_ui_slider_t *self);

lh_u16_t
lh_ui_slider_get_maximum(const lh_ui_slider_t *self);

lh_u16_t
lh_ui_slider_get_value(const lh_ui_slider_t *self);

lh_u16_t
lh_ui_slider_get_step(const lh_ui_slider_t *self);

lh_bool_t
lh_ui_slider_is_vertical(const lh_ui_slider_t *self);

lh_bool_t
lh_ui_slider_is_dragging(const lh_ui_slider_t *self);

/**
 * @brief The size of a slider's thumb along its axis for a track @p cross_extent
 *        thick: at most 8 pixels, 0 for no thickness.
 * @param cross_extent The track's thickness.
 */
lh_u16_t
lh_ui_slider_get_thumb_extent(lh_u16_t cross_extent);

/** @brief Store @p minimum as the minimum of the slider. @param self Not ::lh_null. */
void
lh_ui_slider_set_minimum(lh_ui_slider_t *self, lh_u16_t minimum);

/** @brief Store @p maximum as the maximum of the slider. @param self Not ::lh_null. */
void
lh_ui_slider_set_maximum(lh_ui_slider_t *self, lh_u16_t maximum);

/** @brief The changed of the slider. @param self Not ::lh_null. */
lh_ui_slider_changed_cb
lh_ui_slider_get_changed(const lh_ui_slider_t *self);

/** @brief The context of the slider. @param self Not ::lh_null. */
void *
lh_ui_slider_get_context(const lh_ui_slider_t *self);

/** @brief Store @p context as the context of the slider. @param self Not ::lh_null. */
void
lh_ui_slider_set_context(lh_ui_slider_t *self, void *context);

/** @brief The drag pointer id of the slider. @param self Not ::lh_null. */
lh_u8_t
lh_ui_slider_get_drag_pointer_id(const lh_ui_slider_t *self);

/** @brief Store @p drag_pointer_id as the drag pointer id of the slider. @param self Not ::lh_null.
 */
void
lh_ui_slider_set_drag_pointer_id(lh_ui_slider_t *self, lh_u8_t drag_pointer_id);

/** @brief Store @p dragging as the dragging of the slider. @param self Not ::lh_null. */
void
lh_ui_slider_set_dragging(lh_ui_slider_t *self, lh_bool_t dragging);

/** @brief Store @p value as the value of the slider. @param self Not ::lh_null. */
void
lh_ui_slider_set_value(lh_ui_slider_t *self, lh_u16_t value);

/** @brief Store @p step as the step of the slider. @param self Not ::lh_null. */
void
lh_ui_slider_set_step(lh_ui_slider_t *self, lh_u16_t step);

/** @brief Store @p changed as the changed of the slider. @param self Not ::lh_null. */
void
lh_ui_slider_set_changed(lh_ui_slider_t *self, lh_ui_slider_changed_cb changed);

/** @brief Store @p vertical as the vertical of the slider. @param self Not ::lh_null. */
void
lh_ui_slider_set_vertical(lh_ui_slider_t *self, lh_bool_t vertical);

void
lh_ui_slider_set_step_v(lh_ui_slider_t *self, lh_u16_t step);

void
lh_ui_slider_change_value(lh_ui_slider_t *self, lh_u16_t value);

void
lh_ui_slider_change_vertical(lh_ui_slider_t *self, lh_bool_t vertical);

void
lh_ui_slider_bind_changed(lh_ui_slider_t *self, lh_ui_slider_changed_cb callback, void *context);

void
lh_ui_slider_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_ui_rect_t *bounds, lh_bool_t focused);

void
lh_ui_slider_init(lh_ui_slider_t *self, const lh_ui_rect_t *bounds, const lh_ui_style_t *style);

void
lh_ui_slider_set_range(lh_ui_slider_t *self, lh_u16_t minimum, lh_u16_t maximum);

/**
 * @brief Move the slider by one step for a direction along its axis (right / up
 *        raise it, left / down lower it); a disabled slider or a direction across
 *        its axis does nothing.
 * @param object    The slider's object.
 * @param direction ::LH_UI_INPUT_UP, `_DOWN`, `_LEFT` or `_RIGHT`.
 * @return ::lh_bool_true when the direction was the slider's to take.
 */
lh_bool_t
lh_ui_slider_try_step(lh_ui_object_t *object, lh_u8_t direction);

/**
 * @brief Set the value from the pointer position along the track (the thumb centred
 *        on it), in steps.
 * @param scene The scene, for the absolute bounds.
 * @param self  The slider.
 * @param x     Pointer column in scene pixels.
 * @param y     Pointer row in scene pixels.
 */
void
lh_ui_slider_set_from_pointer(lh_ui_scene_t *scene, lh_ui_slider_t *self, lh_s16_t x, lh_s16_t y);

/**
 * @brief Class slot `focus_move` of a slider: while it has the focus itself, a
 *        direction along its axis moves the value (::lh_ui_slider_try_step) and keeps
 *        the focus.
 * @param scope     The slider's object.
 * @param focused   The focused object.
 * @param direction The direction.
 * @return @p scope when it took the direction, ::lh_null otherwise.
 */
lh_ui_object_t *
lh_ui_slider_move_focus(lh_ui_object_t *scope, const lh_ui_object_t *focused, lh_u8_t direction);

/**
 * @brief Class slot `pointer` of a slider: a press starts a drag and sets the value
 *        under the pointer, a move while dragging follows it, up or cancel ends it.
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
lh_ui_slider_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                     lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

LH_COMPILER_EXTERN_C_END

#endif
