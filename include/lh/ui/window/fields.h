/** @file fields.h @brief Fields of ::lh_ui_window_t. */
#ifndef LH_UI_WINDOW_FIELDS_H
#define LH_UI_WINDOW_FIELDS_H

#define lh_ui_window_fields(object_type, text_ptr_type, length_type, frame_extent_type,            \
                            spacing_type, padding_type, pointer_id_type, coordinate_type,          \
                            bool_type, close_cb_type, context_type)                                \
    object_type object;                                                                            \
    text_ptr_type title;                                                                           \
    length_type title_length;                                                                      \
    spacing_type gap;                                                                              \
    frame_extent_type border_width;                                                                \
    frame_extent_type title_height;                                                                \
    padding_type content_padding_top;                                                              \
    padding_type content_padding_right;                                                            \
    padding_type content_padding_bottom;                                                           \
    padding_type content_padding_left;                                                             \
    pointer_id_type drag_pointer_id;                                                               \
    coordinate_type drag_pointer_x;                                                                \
    coordinate_type drag_pointer_y;                                                                \
    pointer_id_type resize_pointer_id;                                                             \
    coordinate_type resize_pointer_x;                                                              \
    coordinate_type resize_pointer_y;                                                              \
    lh_u16_t resize_start_width;                                                                   \
    lh_u16_t resize_start_height;                                                                  \
    lh_u16_t resize_minimum_width;                                                                 \
    lh_u16_t resize_minimum_height;                                                                \
    bool_type draggable;                                                                           \
    bool_type dragging;                                                                            \
    bool_type resizable;                                                                           \
    bool_type resizing;                                                                            \
    close_cb_type close_callback;                                                                  \
    context_type close_context;                                                                    \
    pointer_id_type close_pointer_id;                                                              \
    bool_type close_pressed
#endif
