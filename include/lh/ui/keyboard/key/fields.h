/** @file fields.h @brief Fields of ::lh_ui_keyboard_key_t. */
#ifndef LH_UI_KEYBOARD_KEY_FIELDS_H
#define LH_UI_KEYBOARD_KEY_FIELDS_H

#define lh_ui_keyboard_key_fields(label_type, label_length_type, value_type)                       \
    label_type label;                                                                              \
    label_length_type label_length;                                                                \
    value_type value
#endif
