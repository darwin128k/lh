/** @file fields.h @brief Fields of ::lh_ui_rect_t. */
#ifndef LH_UI_RECT_FIELDS_H
#define LH_UI_RECT_FIELDS_H

#define lh_ui_rect_fields(x_type, y_type, width_type, height_type)                                 \
    x_type x;                                                                                      \
    y_type y;                                                                                      \
    width_type width;                                                                              \
    height_type height
#endif
