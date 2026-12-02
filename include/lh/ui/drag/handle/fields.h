/** @file fields.h @brief Fields of ::lh_ui_drag_handle_t. */
#ifndef LH_UI_DRAG_HANDLE_FIELDS_H
#define LH_UI_DRAG_HANDLE_FIELDS_H

#define lh_ui_drag_handle_fields(object_type, target_type, coordinate_type, pointer_id_type,       \
                                 bool_type)                                                        \
    object_type object;                                                                            \
    target_type target;                                                                            \
    coordinate_type pointer_x;                                                                     \
    coordinate_type pointer_y;                                                                     \
    pointer_id_type pointer_id;                                                                    \
    bool_type dragging

#endif
