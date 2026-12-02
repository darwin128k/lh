/** @file fields.h @brief Fields of ::lh_ui_text_block_t. */
#ifndef LH_UI_TEXT_BLOCK_FIELDS_H
#define LH_UI_TEXT_BLOCK_FIELDS_H

#define lh_ui_text_block_fields(object_type, text_ptr_type, length_type)                           \
    object_type object;                                                                            \
    text_ptr_type text;                                                                            \
    length_type length
#endif
