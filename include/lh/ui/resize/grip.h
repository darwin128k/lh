/**
 * @file grip.h
 * @brief ::lh_ui_resize_grip_t — a part that resizes another object when it is
 *        dragged.
 *
 * A resize grip is a small box (`lh/ui/box.h`), 8 by 8 pixels by preference, that
 * shows three dots in its style's foreground toward its bottom-right corner. A
 * press on it starts a resize of its target; a move then sets the target's size to
 * the size it had when the press began plus how far the pointer has gone, never
 * below the grip's minimum, and lays the scene out again; up or cancel ends it. It
 * is placed where the caller wants it -- at the end of a window's last row, in a
 * corner -- and moves nothing itself. The target is the caller's and outlives the
 * grip's use of it; a grip with no target takes no press.
 */

#ifndef LH_UI_RESIZE_GRIP_H
#define LH_UI_RESIZE_GRIP_H

#include <lh/ui/resize/grip/fields.h>
#include <lh/ui/scene.h>

typedef struct lh_ui_resize_grip
{
    lh_ui_resize_grip_fields(lh_ui_object_t, lh_ui_object_t *, lh_s16_t, lh_u16_t, lh_u8_t,
                             lh_bool_t);
} lh_ui_resize_grip_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The grip's object, to attach to a parent. @param self Not checked. */
lh_ui_object_t *
lh_ui_resize_grip_get_object_mut(lh_ui_resize_grip_t *self);

/** @brief The grip's object, read-only. @param self Not checked. */
const lh_ui_object_t *
lh_ui_resize_grip_get_object(const lh_ui_resize_grip_t *self);

/** @brief The object a drag resizes, or ::lh_null. @param self Not checked. */
lh_ui_object_t *
lh_ui_resize_grip_get_target_mut(const lh_ui_resize_grip_t *self);

/** @brief Store @p target as the object a drag resizes. @param self Not checked. */
void
lh_ui_resize_grip_set_target(lh_ui_resize_grip_t *self, lh_ui_object_t *target);

/** @brief The column the pointer was at when the resize began. */
lh_s16_t
lh_ui_resize_grip_get_pointer_x(const lh_ui_resize_grip_t *self);

/** @brief Store the column the resize began at. @param self Not checked. */
void
lh_ui_resize_grip_set_pointer_x(lh_ui_resize_grip_t *self, lh_s16_t pointer_x);

/** @brief The row the pointer was at when the resize began. */
lh_s16_t
lh_ui_resize_grip_get_pointer_y(const lh_ui_resize_grip_t *self);

/** @brief Store the row the resize began at. @param self Not checked. */
void
lh_ui_resize_grip_set_pointer_y(lh_ui_resize_grip_t *self, lh_s16_t pointer_y);

/** @brief The target's width when the resize began. @param self Not checked. */
lh_u16_t
lh_ui_resize_grip_get_start_width(const lh_ui_resize_grip_t *self);

/** @brief Store the target's width when the resize began. @param self Not checked. */
void
lh_ui_resize_grip_set_start_width(lh_ui_resize_grip_t *self, lh_u16_t start_width);

/** @brief The target's height when the resize began. @param self Not checked. */
lh_u16_t
lh_ui_resize_grip_get_start_height(const lh_ui_resize_grip_t *self);

/** @brief Store the target's height when the resize began. @param self Not checked. */
void
lh_ui_resize_grip_set_start_height(lh_ui_resize_grip_t *self, lh_u16_t start_height);

/** @brief The smallest width a resize gives the target; 1 by default. */
lh_u16_t
lh_ui_resize_grip_get_minimum_width(const lh_ui_resize_grip_t *self);

/** @brief Store the smallest width, as it is (::lh_ui_resize_grip_set_minimum_size
 *         keeps it at least 1). @param self Not checked. */
void
lh_ui_resize_grip_set_minimum_width(lh_ui_resize_grip_t *self, lh_u16_t minimum_width);

/** @brief The smallest height a resize gives the target; 1 by default. */
lh_u16_t
lh_ui_resize_grip_get_minimum_height(const lh_ui_resize_grip_t *self);

/** @brief Store the smallest height, as it is. @param self Not checked. */
void
lh_ui_resize_grip_set_minimum_height(lh_ui_resize_grip_t *self, lh_u16_t minimum_height);

/** @brief The pointer that resizes, meaningful while ::lh_ui_resize_grip_is_resizing. */
lh_u8_t
lh_ui_resize_grip_get_pointer_id(const lh_ui_resize_grip_t *self);

/** @brief Store the pointer that resizes. @param self Not checked. */
void
lh_ui_resize_grip_set_pointer_id(lh_ui_resize_grip_t *self, lh_u8_t pointer_id);

/** @brief Whether a pointer is resizing the target. @param self Not checked. */
lh_bool_t
lh_ui_resize_grip_is_resizing(const lh_ui_resize_grip_t *self);

/** @brief Store whether a pointer is resizing. @param self Not checked. */
void
lh_ui_resize_grip_set_resizing(lh_ui_resize_grip_t *self, lh_bool_t resizing);

/**
 * @brief Class slot `paint` of a grip: its box, then three 2 by 2 dots in its
 *        style's foreground stepping up from its content's bottom-right corner.
 *        Nothing for a grip with no style or content smaller than 7 by 7.
 * @param object  The grip's object.
 * @param painter The painter.
 * @param bounds  Where it is painted.
 * @param focused Whether it has the focus.
 */
void
lh_ui_resize_grip_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                        const lh_math_rect_t *bounds, lh_bool_t focused);

/**
 * @brief Set the smallest size a resize gives the target; each is kept at least 1.
 * @param self   Not checked.
 * @param width  The smallest width.
 * @param height The smallest height.
 */
void
lh_ui_resize_grip_set_minimum_size(lh_ui_resize_grip_t *self, lh_u16_t width, lh_u16_t height);

/**
 * @brief The target's size for the pointer at (@p x, @p y): the size when the
 *        resize began plus how far the pointer went, each between the minimum and
 *        65535.
 * @param self   Not checked.
 * @param x      Column in scene pixels.
 * @param y      Row in scene pixels.
 * @param width  Receives the width; not checked.
 * @param height Receives the height; not checked.
 */
void
lh_ui_resize_grip_get_size_for(const lh_ui_resize_grip_t *self, lh_s16_t x, lh_s16_t y,
                               lh_u16_t *width, lh_u16_t *height);

/**
 * @brief Class slot `pointer` of a grip: a press on it starts a resize, a move of
 *        that pointer resizes the target and lays the scene out, up or cancel ends
 *        it.
 * @param scene      The scene dispatching the event.
 * @param object     The grip's object.
 * @param target     The object under the pointer.
 * @param pointer_id The pointer.
 * @param action     What it did.
 * @param x          Column in scene pixels.
 * @param y          Row in scene pixels.
 * @return ::lh_bool_true when the grip took the event.
 */
lh_bool_t
lh_ui_resize_grip_pointer(lh_ui_scene_t *scene, lh_ui_object_t *object, lh_ui_object_t *target,
                          lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x,
                          lh_s16_t y);

/**
 * @brief Initialize a grip at @p bounds that resizes @p target, preferring 8 by 8
 *        pixels, a minimum of 1 by 1, not resizing.
 * @param self   Not checked.
 * @param bounds Its bounds; copied.
 * @param target The object to resize, or ::lh_null for none yet.
 */
void
lh_ui_resize_grip_init(lh_ui_resize_grip_t *self, const lh_math_rect_t *bounds,
                       lh_ui_object_t *target);

LH_COMPILER_EXTERN_C_END

#endif
