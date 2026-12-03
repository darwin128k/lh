/**
 * @file button.h
 * @brief ::lh_ui_button_t — a focusable text button with an activation callback.
 *
 * Text, style, callback and context are borrowed. A scene activates the
 * focused button when the pad's A button is pressed.
 */

#ifndef LH_UI_BUTTON_H
#define LH_UI_BUTTON_H

#include <lh/ui/button/activate/cb.h>
#include <lh/ui/button/fields.h>
#include <lh/ui/object.h>
#include <lh/ui/painter.h>

typedef struct lh_ui_button
{
    lh_ui_button_fields(lh_ui_object_t, const char *, lh_u16_t, lh_ui_button_activate_cb, void *);
} lh_ui_button_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Embedded object to attach to a parent or use as a scene root. */
lh_ui_object_t *
lh_ui_button_get_object_mut(lh_ui_button_t *self);

/** @brief Borrowed label text. */
const char *
lh_ui_button_get_text(const lh_ui_button_t *self);

/** @brief Label length in bytes. */
lh_u16_t
lh_ui_button_get_length(const lh_ui_button_t *self);

/** @brief Store borrowed label text without invalidating the object. */
void
lh_ui_button_set_label_text(lh_ui_button_t *self, const char *text);

/** @brief Store label length in bytes without invalidating the object. */
void
lh_ui_button_set_length(lh_ui_button_t *self, lh_u16_t length);

/** @brief Activation callback installed on this button. */
lh_ui_button_activate_cb
lh_ui_button_get_activate_callback(const lh_ui_button_t *self);

/** @brief Store the activation callback. */
void
lh_ui_button_set_activate_callback(lh_ui_button_t *self, lh_ui_button_activate_cb callback);

/** @brief Borrowed callback context. */
const void *
lh_ui_button_get_context(const lh_ui_button_t *self);

/** @brief Mutable callback context. */
void *
lh_ui_button_get_context_mut(lh_ui_button_t *self);

/** @brief Store the borrowed callback context. */
void
lh_ui_button_set_context(lh_ui_button_t *self, void *context);

/**
 * @brief Paint the button: its background and its label.
 *
 * The painter and the bounds are borrowed; the callback draws into the given
 * bounds and does not own anything.
 *
 * @param object  The button object; not ::lh_null.
 * @param painter The painter to draw with; not ::lh_null.
 * @param bounds  The bounds of the button in scene pixels; not ::lh_null.
 * @param focused Whether the button holds the focus.
 */
void
lh_ui_button_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                   const lh_math_rect_t *bounds, lh_bool_t focused);

/**
 * @brief Activate the button: call its callback when the button is enabled.
 *
 * The callback and its context belong to the button and are borrowed.
 *
 * @param object The button object; not ::lh_null.
 */
void
lh_ui_button_activate_object(lh_ui_object_t *object);

/** @brief Replace the borrowed label text. */
void
lh_ui_button_change_text(lh_ui_button_t *self, const char *text, lh_u16_t length);

/** @brief Bind a borrowed activation callback and context; either may be null. */
void
lh_ui_button_set_activate(lh_ui_button_t *self, lh_ui_button_activate_cb callback, void *context);

/** @brief Initialize a focusable button; bounds are copied, text and style are borrowed. */
void
lh_ui_button_init(lh_ui_button_t *self, const lh_math_rect_t *bounds, const char *text,
                  lh_u16_t length, const lh_ui_style_t *style);

LH_COMPILER_EXTERN_C_END

#endif
