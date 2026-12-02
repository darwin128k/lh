/** @file fields.h @brief Fields of ::lh_ui_text_field_t. */
#ifndef LH_UI_TEXT_FIELD_FIELDS_H
#define LH_UI_TEXT_FIELD_FIELDS_H

#define lh_ui_text_field_fields(object_type, text_ptr_type, length_type)                           \
    object_type object;                                                                            \
    text_ptr_type buffer;                                                                          \
    length_type capacity;                                                                          \
    length_type length;                                                                            \
    length_type cursor
#endif
