/**
 * @file key.h
 * @brief ::lh_ui_keyboard_key_t — one borrowed label and application-defined value.
 */

#ifndef LH_UI_KEYBOARD_KEY_H
#define LH_UI_KEYBOARD_KEY_H

#include <lh/core/numeric/fixed/types.h>
#include <lh/ui/keyboard/key/fields.h>
#include <lh/core/compiler/extern/c.h>

/** @brief A selectable key; value zero makes a blank, non-selectable grid cell. */
typedef struct lh_ui_keyboard_key
{
    lh_ui_keyboard_key_fields(const char *, lh_u16_t, lh_u32_t);
} lh_ui_keyboard_key_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Get the borrowed label string. */
const char *
lh_ui_keyboard_key_get_label(const lh_ui_keyboard_key_t *self);

/** @brief Replace the borrowed label pointer. */
void
lh_ui_keyboard_key_set_label(lh_ui_keyboard_key_t *self, const char *label);

/** @brief Get label length in bytes, excluding any terminator. */
lh_u16_t
lh_ui_keyboard_key_get_label_length(const lh_ui_keyboard_key_t *self);

/** @brief Set label length in bytes. */
void
lh_ui_keyboard_key_set_label_length(lh_ui_keyboard_key_t *self, lh_u16_t length);

/** @brief Get the application-defined value; zero means this cell is blank. */
lh_u32_t
lh_ui_keyboard_key_get_value(const lh_ui_keyboard_key_t *self);

/** @brief Set the application-defined value; zero makes this cell blank. */
void
lh_ui_keyboard_key_set_value(lh_ui_keyboard_key_t *self, lh_u32_t value);

LH_COMPILER_EXTERN_C_END

#endif
