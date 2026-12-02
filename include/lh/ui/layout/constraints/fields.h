/** @file fields.h @brief Fields of ::lh_ui_layout_constraints_t. */
#ifndef LH_UI_LAYOUT_CONSTRAINTS_FIELDS_H
#define LH_UI_LAYOUT_CONSTRAINTS_FIELDS_H

#define lh_ui_layout_constraints_fields(extent_type, weight_type)                                  \
    extent_type minimum_width;                                                                     \
    extent_type minimum_height;                                                                    \
    extent_type maximum_width;                                                                     \
    extent_type maximum_height;                                                                    \
    weight_type shrink
#endif
