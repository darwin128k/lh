/** @file fields.h @brief Fields of ::lh_pixel_buffer_t. */
#ifndef LH_PIXEL_BUFFER_FIELDS_H
#define LH_PIXEL_BUFFER_FIELDS_H

#define lh_pixel_buffer_fields(pixels_type, extent_type)                                           \
    pixels_type pixels;                                                                            \
    extent_type width;                                                                             \
    extent_type height;                                                                            \
    extent_type stride

#endif
