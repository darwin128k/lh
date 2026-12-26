/**
 * @file fields.h
 * @brief Member fields of ::lh_os_system_win_layer_t.
 */

#ifndef LH_SRC_OS_SYSTEM_WIN_WINDOW_LAYER_FIELDS_H
#define LH_SRC_OS_SYSTEM_WIN_WINDOW_LAYER_FIELDS_H

/**
 * @def lh_os_system_win_layer_fields
 * @brief The device context and the bitmap in it, what the bitmap took the place of, its
 *        pixels and their size.
 */
#define lh_os_system_win_layer_fields                                                              \
    lh_os_system_win_handle_t dc;                                                                  \
    lh_os_system_win_handle_t bitmap;                                                              \
    lh_os_system_win_handle_t previous;                                                            \
    lh_byte_t *pixels;                                                                             \
    int width;                                                                                     \
    int height

#endif /* LH_SRC_OS_SYSTEM_WIN_WINDOW_LAYER_FIELDS_H */
