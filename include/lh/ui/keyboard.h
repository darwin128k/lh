/**
 * @file keyboard.h
 * @brief ::lh_ui_keyboard_t — a retained, allocation-free grid of caller-defined keys.
 *
 * Key labels and values are borrowed. Directional input moves the selected
 * cell, accept calls the application's value callback, and pointer input
 * selects and activates cells. The component does not know about text fields
 * or interpret key values; an application may route values to any model.
 *
 * A keyboard is a box (`lh/ui/box.h`, its own style) whose content is a grid of
 * keys; every key is a part, a box of the key style, as CSS would style the
 * buttons of a grid: its background and border, and its label centred inside its
 * border and padding in the style's foreground. The selected key of a focused
 * keyboard takes the focused state, the others the keyboard's own. The key style
 * is the caller's and starts empty: a keyboard without it draws only its box.
 * ::lh_ui_keyboard_try_get_key_bounds says where a key sits, for the paint; the
 * pointer finds a key in the same grid.
 */

#ifndef LH_UI_KEYBOARD_H
#define LH_UI_KEYBOARD_H

#include <lh/ui/keyboard/activate/cb.h>
#include <lh/ui/keyboard/fields.h>
#include <lh/ui/keyboard/key.h>
#include <lh/ui/scene.h>

typedef struct lh_ui_keyboard
{
    lh_ui_keyboard_fields(lh_ui_object_t, const lh_ui_keyboard_key_t *, lh_ui_keyboard_activate_cb,
                          void *, const lh_ui_style_t *);
} lh_ui_keyboard_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Get the embedded object used to attach the keyboard to a scene. */
lh_ui_object_t *
lh_ui_keyboard_get_object_mut(lh_ui_keyboard_t *self);

/** @brief Get the borrowed row-major key table. */
const lh_ui_keyboard_key_t *
lh_ui_keyboard_get_keys(const lh_ui_keyboard_t *self);

/** @brief Set the borrowed key table; count and selected index must remain valid. */
void
lh_ui_keyboard_set_keys(lh_ui_keyboard_t *self, const lh_ui_keyboard_key_t *keys);

/** @brief Get the application's activation callback, or ::lh_null. */
lh_ui_keyboard_activate_cb
lh_ui_keyboard_get_activate(const lh_ui_keyboard_t *self);

/** @brief Set the activation callback without changing its context. */
void
lh_ui_keyboard_set_activate(lh_ui_keyboard_t *self, lh_ui_keyboard_activate_cb activate);

/** @brief Get the borrowed callback context. */
void *
lh_ui_keyboard_get_context(const lh_ui_keyboard_t *self);

/** @brief Set the borrowed callback context without changing the callback. */
void
lh_ui_keyboard_set_context(lh_ui_keyboard_t *self, void *context);

/** @brief Get the number of row-major key entries. */
lh_u8_t
lh_ui_keyboard_get_key_count(const lh_ui_keyboard_t *self);

/** @brief Set entry count; the key table and selected index must remain valid. */
void
lh_ui_keyboard_set_key_count(lh_ui_keyboard_t *self, lh_u8_t count);

/** @brief Get the number of grid columns. */
lh_u8_t
lh_ui_keyboard_get_columns(const lh_ui_keyboard_t *self);

/** @brief Set column count; it must remain nonzero. */
void
lh_ui_keyboard_set_columns(lh_ui_keyboard_t *self, lh_u8_t columns);

/** @brief Get the row-major selected index. */
lh_u8_t
lh_ui_keyboard_get_selected_index(const lh_ui_keyboard_t *self);

/** @brief Set the selected index without validation or damage invalidation. */
void
lh_ui_keyboard_set_selected_index(lh_ui_keyboard_t *self, lh_u8_t index);

/** @brief The object of the keyboard. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_keyboard_get_object(const lh_ui_keyboard_t *self);

/** @brief The style of the keys, or ::lh_null for none. @param self Not checked. */
const lh_ui_style_t *
lh_ui_keyboard_get_key_style(const lh_ui_keyboard_t *self);

/**
 * @brief Store @p style as the keys', without repainting
 *        (::lh_ui_keyboard_change_key_style repaints).
 * @param self  Not checked.
 * @param style The caller's, kept alive while the keyboard uses it; ::lh_null for
 *              no keys drawn.
 */
void
lh_ui_keyboard_set_key_style(lh_ui_keyboard_t *self, const lh_ui_style_t *style);

/** @brief Get the embedded object through a const keyboard. */
const lh_ui_object_t *
lh_ui_keyboard_get_object_const(const lh_ui_keyboard_t *self);

/**
 * @brief Set the keys' style and repaint the keyboard when it changed.
 * @param self  Not checked.
 * @param style As for ::lh_ui_keyboard_set_key_style.
 */
void
lh_ui_keyboard_change_key_style(lh_ui_keyboard_t *self, const lh_ui_style_t *style);

/**
 * @brief The rectangle the keys lie in: @p bounds less the border and the padding
 *        of the keyboard's style (::lh_ui_box_get_content), or @p bounds itself for
 *        a keyboard with no style.
 * @param self    Not checked.
 * @param bounds  Where the keyboard is; not checked.
 * @param content Receives the rectangle; not checked.
 */
void
lh_ui_keyboard_get_content(const lh_ui_keyboard_t *self, const lh_math_rect_t *bounds,
                           lh_math_rect_t *content);

/**
 * @brief Where key @p index sits in the grid laid over @p content: the grid's
 *        columns and rows share the content's width and height, the extra pixels
 *        going to the later cells.
 * @param self    Not checked; its column count is not 0.
 * @param content The keys' rectangle (::lh_ui_keyboard_get_content); not checked.
 * @param index   A key below the key count; not checked.
 * @param key     Receives the key's rectangle; untouched on failure.
 * @return ::lh_bool_false for a cell with no width or no height (a content too
 *         small for the grid); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_ui_keyboard_try_get_key_bounds(const lh_ui_keyboard_t *self, const lh_math_rect_t *content,
                                  lh_u8_t index, lh_math_rect_t *key);

/**
 * @brief Initialize over caller-owned keys; count/columns must be nonzero and a key
 *        selectable. The key style starts empty (::lh_ui_keyboard_set_key_style).
 */
lh_bool_t
lh_ui_keyboard_try_init(lh_ui_keyboard_t *self, const lh_math_rect_t *bounds,
                        const lh_ui_keyboard_key_t *keys, lh_u8_t count, lh_u8_t columns,
                        const lh_ui_style_t *style, lh_ui_keyboard_activate_cb activate,
                        void *context);

/** @brief Select an enabled key by row-major index; false leaves selection unchanged. */
lh_bool_t
lh_ui_keyboard_try_set_selected_index(lh_ui_keyboard_t *self, lh_u8_t index);

/** @brief Activate the selected key through the borrowed application callback. */
void
lh_ui_keyboard_activate(lh_ui_keyboard_t *self);

/**
 * @brief Which key's cell covers @p point: the grid of
 *        ::lh_ui_keyboard_try_get_key_bounds, so the pointer finds exactly what the
 *        paint draws.
 * @param self    Not checked; its column count is not 0.
 * @param content The keys' rectangle (::lh_ui_keyboard_get_content); not checked.
 * @param point   In the same coordinates as @p content.
 * @param index   Receives the key's index, which may be a key with no value;
 *                untouched on failure; not checked.
 * @return ::lh_bool_false when no cell covers @p point; ::lh_bool_true otherwise.
 */
lh_bool_t
lh_ui_keyboard_try_find_key(const lh_ui_keyboard_t *self, const lh_math_rect_t *content,
                            lh_math_point_t point, lh_u8_t *index);

/**
 * @brief The paint slot: the keyboard's box, then every key that has a value as a
 *        box of the key style with its label centred in its content
 *        (::lh_ui_keyboard_try_get_key_bounds). Nothing for a keyboard with no
 *        style; only the box without a key style.
 */
void
lh_ui_keyboard_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                     const lh_math_rect_t *bounds, lh_bool_t focused);

/** @brief Object-class activation adapter. */
void
lh_ui_keyboard_activate_object(lh_ui_object_t *object);

/** @brief Directional navigation handler used by the scene. */
lh_ui_object_t *
lh_ui_keyboard_move_focus(lh_ui_object_t *scope, const lh_ui_object_t *focused, lh_u8_t direction);

/** @brief Pointer handler used by the scene for cell selection and activation. */
lh_bool_t
lh_ui_keyboard_pointer(lh_ui_scene_t *scene, lh_ui_object_t *handler, lh_ui_object_t *target,
                       lh_u8_t pointer_id, lh_ui_pointer_action_t action, lh_s16_t x, lh_s16_t y);

LH_COMPILER_EXTERN_C_END

#endif
