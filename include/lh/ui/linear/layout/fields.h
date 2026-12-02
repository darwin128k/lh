/** @file fields.h @brief Fields of ::lh_ui_linear_layout_t. */
#ifndef LH_UI_LINEAR_LAYOUT_FIELDS_H
#define LH_UI_LINEAR_LAYOUT_FIELDS_H

#define lh_ui_linear_layout_fields(object_type, direction_type, alignment_type, extent_type)       \
    object_type object;                                                                            \
    direction_type direction;                                                                      \
    alignment_type alignment;                                                                      \
    alignment_type main_alignment;                                                                 \
    extent_type gap;                                                                               \
    extent_type padding_top;                                                                       \
    extent_type padding_right;                                                                     \
    extent_type padding_bottom;                                                                    \
    extent_type padding_left
#endif
