/** @file fields.h @brief Fields of ::lh_ui_resize_grip_t. */
#ifndef LH_UI_RESIZE_GRIP_FIELDS_H
#define LH_UI_RESIZE_GRIP_FIELDS_H

#define lh_ui_resize_grip_fields(object_type, target_type, coordinate_type, extent_type,           \
                                 pointer_id_type, bool_type)                                       \
    object_type object;                                                                            \
    target_type target;                                                                            \
    coordinate_type pointer_x;                                                                     \
    coordinate_type pointer_y;                                                                     \
    extent_type start_width;                                                                       \
    extent_type start_height;                                                                      \
    extent_type minimum_width;                                                                     \
    extent_type minimum_height;                                                                    \
    pointer_id_type pointer_id;                                                                    \
    bool_type resizing

#endif
