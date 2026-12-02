/**
 * @file keyboard.h
 * @brief ::lh_ui_keyboard_t — a retained, allocation-free grid of caller-defined keys.
 *
 * Key labels and values are borrowed. Directional input moves the selected
 * cell, accept calls the application's value callback, and pointer input
 * selects and activates cells. The component does not know about text fields
 * or interpret key values; an application may route values to any model.
 */
#ifndef LH_UI_KEYBOARD_H
#define LH_UI_KEYBOARD_H

#include <lh/ui/keyboard/activate/cb.h>
#include <lh/ui/keyboard/fields.h>
#include <lh/ui/keyboard/key.h>
#include <lh/ui/object.h>
#include <lh/ui/painter.h>
#include <lh/ui/scene.h>

typedef struct lh_ui_keyboard
{
    lh_ui_keyboard_fields(lh_ui_object_t, const lh_ui_keyboard_key_t *,
                          lh_ui_keyboard_activate_cb, void *);
} lh_ui_keyboard_t;

/** @brief Get the embedded object used to attach the keyboard to a scene. */
lh_ui_object_t *lh_ui_keyboard_get_object(lh_ui_keyboard_t *self);
/** @brief Get the embedded object through a const keyboard. */
const lh_ui_object_t *lh_ui_keyboard_get_object_const(const lh_ui_keyboard_t *self);
/** @brief Get the borrowed row-major key table. */
const lh_ui_keyboard_key_t *lh_ui_keyboard_get_keys(const lh_ui_keyboard_t *self);
/** @brief Set the borrowed key table; count and selected index must remain valid. */
void lh_ui_keyboard_set_keys(lh_ui_keyboard_t *self, const lh_ui_keyboard_key_t *keys);
/** @brief Get the application's activation callback, or ::lh_null. */
lh_ui_keyboard_activate_cb lh_ui_keyboard_get_activate(const lh_ui_keyboard_t *self);
/** @brief Set the activation callback without changing its context. */
void lh_ui_keyboard_set_activate(lh_ui_keyboard_t *self,
                                 lh_ui_keyboard_activate_cb activate);
/** @brief Get the borrowed callback context. */
void *lh_ui_keyboard_get_context(const lh_ui_keyboard_t *self);
/** @brief Set the borrowed callback context without changing the callback. */
void lh_ui_keyboard_set_context(lh_ui_keyboard_t *self, void *context);
/** @brief Get the number of row-major key entries. */
lh_u8_t lh_ui_keyboard_get_key_count(const lh_ui_keyboard_t *self);
/** @brief Set entry count; the key table and selected index must remain valid. */
void lh_ui_keyboard_set_key_count(lh_ui_keyboard_t *self, lh_u8_t count);
/** @brief Get the number of grid columns. */
lh_u8_t lh_ui_keyboard_get_columns(const lh_ui_keyboard_t *self);
/** @brief Set column count; it must remain nonzero. */
void lh_ui_keyboard_set_columns(lh_ui_keyboard_t *self, lh_u8_t columns);
/** @brief Get the row-major selected index. */
lh_u8_t lh_ui_keyboard_get_selected_index(const lh_ui_keyboard_t *self);
/** @brief Set the selected index without validation or damage invalidation. */
void lh_ui_keyboard_set_selected_index(lh_ui_keyboard_t *self, lh_u8_t index);
/** @brief Initialize over caller-owned keys; count/columns must be nonzero and a key selectable. */
lh_bool_t lh_ui_keyboard_try_init(lh_ui_keyboard_t *self, const lh_ui_rect_t *bounds,
                                 const lh_ui_keyboard_key_t *keys, lh_u8_t count,
                                 lh_u8_t columns, const lh_ui_style_t *style,
                                 lh_ui_keyboard_activate_cb activate, void *context);
/** @brief Select an enabled key by row-major index; false leaves selection unchanged. */
lh_bool_t lh_ui_keyboard_try_set_selected_index(lh_ui_keyboard_t *self, lh_u8_t index);
/** @brief Activate the selected key through the borrowed application callback. */
void lh_ui_keyboard_activate(lh_ui_keyboard_t *self);
/** @brief Object-class activation adapter. */
void lh_ui_keyboard_activate_object(lh_ui_object_t *object);
/** @brief Paint the key grid using normal and focused style colors. */
void lh_ui_keyboard_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                          const lh_ui_rect_t *bounds, lh_bool_t focused);
/** @brief Directional navigation handler used by the scene. */
lh_ui_object_t *lh_ui_keyboard_move_focus(lh_ui_object_t *scope,
                                         const lh_ui_object_t *focused,
                                         lh_u8_t direction);
/** @brief Pointer handler used by the scene for cell selection and activation. */
lh_bool_t lh_ui_keyboard_pointer(lh_ui_scene_t *scene, lh_ui_object_t *handler,
                                 lh_ui_object_t *target, lh_u8_t pointer_id,
                                 lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

#endif
