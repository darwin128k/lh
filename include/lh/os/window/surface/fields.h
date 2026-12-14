/**
 * @file fields.h
 * @brief Macro for declaring the members of ::lh_os_window_surface_t.
 */

#ifndef LH_OS_WINDOW_SURFACE_FIELDS_H
#define LH_OS_WINDOW_SURFACE_FIELDS_H

/**
 * @def lh_os_window_surface_fields
 * @brief The non-owning pixel view members.
 *
 * @param pixels_type Type of the first pixel pointer.
 * @param width_type Type of the pixel width.
 * @param height_type Type of the pixel height.
 * @param stride_type Type of the bytes between rows.
 */
#define lh_os_window_surface_fields(pixels_type, width_type, height_type, stride_type)             \
    pixels_type pixels;                                                                            \
    width_type width;                                                                              \
    height_type height;                                                                            \
    stride_type stride

#endif /* LH_OS_WINDOW_SURFACE_FIELDS_H */
