/** @file key.c @brief One borrowed label and value in a virtual keyboard. */

#include <lh/ui/keyboard/key.h>

const char *
lh_ui_keyboard_key_get_label(const lh_ui_keyboard_key_t *self)
{
    return self->label;
}

void
lh_ui_keyboard_key_set_label(lh_ui_keyboard_key_t *self, const char *label)
{
    self->label = label;
}

lh_u16_t
lh_ui_keyboard_key_get_label_length(const lh_ui_keyboard_key_t *self)
{
    return self->label_length;
}

void
lh_ui_keyboard_key_set_label_length(lh_ui_keyboard_key_t *self, lh_u16_t length)
{
    self->label_length = length;
}

lh_u32_t
lh_ui_keyboard_key_get_value(const lh_ui_keyboard_key_t *self)
{
    return self->value;
}

void
lh_ui_keyboard_key_set_value(lh_ui_keyboard_key_t *self, lh_u32_t value)
{
    self->value = value;
}
