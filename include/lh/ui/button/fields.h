/** @file fields.h @brief Fields of ::lh_ui_button_t. */
#ifndef LH_UI_BUTTON_FIELDS_H
#define LH_UI_BUTTON_FIELDS_H

#define lh_ui_button_fields(object_type, text_ptr_type, length_type, callback_type, context_type)  \
    object_type object;                                                                            \
    text_ptr_type text;                                                                            \
    length_type length;                                                                            \
    callback_type activate_callback;                                                               \
    context_type context
#endif
