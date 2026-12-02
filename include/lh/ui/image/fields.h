/** @file fields.h @brief Fields of ::lh_ui_image_t. */
#ifndef LH_UI_IMAGE_FIELDS_H
#define LH_UI_IMAGE_FIELDS_H

#define lh_ui_image_fields(width_type, height_type, pixel_ptr_type, bool_type)                     \
    width_type width;                                                                              \
    height_type height;                                                                            \
    pixel_ptr_type pixels;                                                                         \
    bool_type opaque
#endif
