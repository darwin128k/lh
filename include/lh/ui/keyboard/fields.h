/** @file fields.h @brief Fields of ::lh_ui_keyboard_t. */
#ifndef LH_UI_KEYBOARD_FIELDS_H
#define LH_UI_KEYBOARD_FIELDS_H

#define lh_ui_keyboard_fields(object_type, key_ptr_type, callback_type, context_type,              \
                              style_ptr_type)                                                      \
    object_type object;                                                                            \
    key_ptr_type keys;                                                                             \
    style_ptr_type key_style;                                                                      \
    callback_type activate;                                                                        \
    context_type context;                                                                          \
    lh_u8_t key_count;                                                                             \
    lh_u8_t columns;                                                                               \
    lh_u8_t selected_index
#endif
