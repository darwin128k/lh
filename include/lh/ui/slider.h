/**
 * @file slider.h
 * @brief ::lh_ui_slider_t — a focusable range control for keys, touch and mouse.
 *
 * Range values and callback context are owned by the caller. The scene routes
 * directional input to a focused slider and captures pointers while dragging.
 *
 * A slider is a box (`lh/ui/box.h`, its own style) holding two parts, each a box of
 * its own style, as CSS styles a range input's track and thumb: the track, a thin
 * bar along the axis (its style's background; its foreground fills it up to the
 * value), and the thumb (its style's background, border and padding). The part
 * styles are the caller's and start empty: a slider without them draws only its
 * box. Every part takes the slider's state, so a focused slider draws its parts in
 * their focused colours. ::lh_ui_slider_get_parts says where the parts sit, for the
 * paint and the pointer alike.
 */

#ifndef LH_UI_SLIDER_H
#define LH_UI_SLIDER_H

#include <lh/ui/scene.h>
#include <lh/ui/slider/changed/cb.h>
#include <lh/ui/slider/fields.h>

typedef struct lh_ui_slider
{
    lh_ui_slider_fields(lh_ui_object_t, lh_ui_slider_changed_cb, void *, lh_u16_t, lh_bool_t,
                        lh_u8_t, const lh_ui_style_t *);
} lh_ui_slider_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_ui_object_t *
lh_ui_slider_get_object_mut(lh_ui_slider_t *self);

/** @brief The slider's object, read-only. @param self Not checked. */
const lh_ui_object_t *
lh_ui_slider_get_object(const lh_ui_slider_t *self);

/** @brief The style of the track, or ::lh_null for none. @param self Not checked. */
const lh_ui_style_t *
lh_ui_slider_get_track_style(const lh_ui_slider_t *self);

/** @brief The style of the thumb, or ::lh_null for none. @param self Not checked. */
const lh_ui_style_t *
lh_ui_slider_get_thumb_style(const lh_ui_slider_t *self);

/**
 * @brief Store @p style as the track's, without repainting
 *        (::lh_ui_slider_change_track_style repaints).
 * @param self  Not checked.
 * @param style The caller's, kept alive while the slider uses it; ::lh_null for no
 *              track.
 */
void
lh_ui_slider_set_track_style(lh_ui_slider_t *self, const lh_ui_style_t *style);

/**
 * @brief Store @p style as the thumb's, without repainting
 *        (::lh_ui_slider_change_thumb_style repaints).
 * @param self  Not checked.
 * @param style The caller's, kept alive while the slider uses it; ::lh_null for no
 *              thumb.
 */
void
lh_ui_slider_set_thumb_style(lh_ui_slider_t *self, const lh_ui_style_t *style);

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

/**
 * @brief The rectangle the slider's parts lie in: @p bounds less the border and the
 *        padding of the slider's style (::lh_ui_box_get_content), or @p bounds
 *        itself for a slider with no style.
 * @param self    Not checked.
 * @param bounds  Where the slider is; not checked.
 * @param content Receives the rectangle; not checked.
 */
void
lh_ui_slider_get_content(const lh_ui_slider_t *self, const lh_math_rect_t *bounds,
                         lh_math_rect_t *content);

/**
 * @brief The thumb's size along the axis for parts lying in @p content
 *        (::lh_ui_slider_get_thumb_extent of its thickness across the axis).
 * @param self    Not checked.
 * @param content The parts' rectangle (::lh_ui_slider_get_content); not checked.
 */
lh_u16_t
lh_ui_slider_get_thumb_size(const lh_ui_slider_t *self, const lh_math_rect_t *content);

/**
 * @brief How far along @p travel the value puts the thumb: `travel` scaled by
 *        where the value sits in the range, rounded down; 0 for an empty range.
 * @param self   Not checked.
 * @param travel The travel (::lh_ui_slider_get_travel).
 */
lh_u32_t
lh_ui_slider_get_offset(const lh_ui_slider_t *self, lh_u32_t travel);

void
lh_ui_slider_set_step_v(lh_ui_slider_t *self, lh_u16_t step);

void
lh_ui_slider_change_value(lh_ui_slider_t *self, lh_u16_t value);

void
lh_ui_slider_change_vertical(lh_ui_slider_t *self, lh_bool_t vertical);

void
lh_ui_slider_bind_changed(lh_ui_slider_t *self, lh_ui_slider_changed_cb callback, void *context);

/**
 * @brief Set the track's style and repaint the slider when it changed.
 * @param self  Not checked.
 * @param style As for ::lh_ui_slider_set_track_style.
 */
void
lh_ui_slider_change_track_style(lh_ui_slider_t *self, const lh_ui_style_t *style);

/**
 * @brief Set the thumb's style and repaint the slider when it changed.
 * @param self  Not checked.
 * @param style As for ::lh_ui_slider_set_thumb_style.
 */
void
lh_ui_slider_change_thumb_style(lh_ui_slider_t *self, const lh_ui_style_t *style);

void
lh_ui_slider_init(lh_ui_slider_t *self, const lh_math_rect_t *bounds, const lh_ui_style_t *style);

/**
 * @brief How far the thumb travels along the axis in @p content: its length less
 *        the thumb, 0 when the thumb fills it.
 * @param self    Not checked.
 * @param content The parts' rectangle (::lh_ui_slider_get_content); not checked.
 */
lh_u32_t
lh_ui_slider_get_travel(const lh_ui_slider_t *self, const lh_math_rect_t *content);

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
 * @brief Where the parts sit in @p content: the track (a bar a quarter of the
 *        thickness, at least 1, centred across the axis, from the thumb's centre at
 *        one end to its centre at the other), its filled part up to the value
 *        (from the left, or from the bottom of a vertical slider) and the thumb (a
 *        square at the value).
 * @param self    Not checked.
 * @param content The parts' rectangle (::lh_ui_slider_get_content); not checked.
 * @param track   Receives the track; not checked.
 * @param fill    Receives the filled part, empty at the minimum; not checked.
 * @param thumb   Receives the thumb; not checked.
 */
void
lh_ui_slider_get_parts(const lh_ui_slider_t *self, const lh_math_rect_t *content, lh_math_rect_t *track,
                       lh_math_rect_t *fill, lh_math_rect_t *thumb);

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

void
lh_ui_slider_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_math_rect_t *bounds, lh_bool_t focused);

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
