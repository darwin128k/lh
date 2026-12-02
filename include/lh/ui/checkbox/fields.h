/** @file fields.h @brief Fields of ::lh_ui_checkbox_t. */
#ifndef LH_UI_CHECKBOX_FIELDS_H
#define LH_UI_CHECKBOX_FIELDS_H

#define lh_ui_checkbox_fields(object_type, text_ptr_type, length_type, bool_type, callback_type,   \
                              context_type)                                                        \
    object_type object;                                                                            \
    text_ptr_type text;                                                                            \
    length_type length;                                                                            \
    bool_type checked;                                                                             \
    callback_type changed;                                                                         \
    context_type context
#endif
