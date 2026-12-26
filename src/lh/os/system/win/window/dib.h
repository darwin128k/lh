/**
 * @file dib.h
 * @brief Backend-private: a 32-bit top-down bitmap whose pixels are ours to write.
 *
 * What a translucent window and an icon are both made of.
 */

#ifndef LH_SRC_OS_SYSTEM_WIN_WINDOW_DIB_H
#define LH_SRC_OS_SYSTEM_WIN_WINDOW_DIB_H

#include <lh/core/compiler/extern/c.h>
#include <lh/os/system/win/gdi32.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Describe @p width x @p height pixels of 32 bits, top row first.
 *
 * @param self Receives the header; not null.
 */
lh_void
lh_os_system_win_bitmap_info_header_init(lh_os_system_win_bitmap_info_header_t *self, int width,
                                         int height);

/**
 * @brief Make a bitmap of @p width x @p height pixels, B, G, R, A in memory, all zero.
 *
 * @param pixels Receives where they are; they live as long as the bitmap. Not null.
 * @return The bitmap, ended with ::DeleteObject, or null.
 */
lh_os_system_win_handle_t
lh_os_system_win_dib_create(int width, int height, lh_byte_t **pixels);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_WIN_WINDOW_DIB_H */
