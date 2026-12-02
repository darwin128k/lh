/** @file fields.h @brief Fields of ::lh_ui_damage_t. */
#ifndef LH_UI_DAMAGE_FIELDS_H
#define LH_UI_DAMAGE_FIELDS_H

#define lh_ui_damage_fields(rect_ptr_type, rect_type, capacity_type, size_type)                    \
    rect_ptr_type rectangles;                                                                      \
    rect_type bounds;                                                                              \
    capacity_type capacity;                                                                        \
    size_type size
#endif
