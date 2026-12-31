/**
 * @file dib.c
 * @brief Implementation of `lh/os/system/win/window/dib.h`.
 */

#include <lh/os/system/win/window/dib.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/memory.h>

lh_void
lh_os_system_win_bitmap_info_header_init(lh_os_system_win_bitmap_info_header_t *self, int width,
                                         int height)
{
    lh_assert_runtime_ref(self);
    lh_memory_set(self, sizeof(lh_ptr_deref(self)), 0);
    self->size = lh_cast_static(lh_os_system_win_dword_t, sizeof(lh_ptr_deref(self)));
    self->width = width;
    self->height = -height;
    self->planes = 1U;
    self->bit_count = 32U;
    self->compression = LH_OS_SYSTEM_WIN_BI_RGB;
}

lh_os_system_win_handle_t
lh_os_system_win_dib_create(int width, int height, lh_byte_t **pixels)
{
    lh_assert_runtime_ref(pixels);
    lh_os_system_win_bitmap_info_header_t info;
    lh_ptr bits = lh_null;

    lh_os_system_win_bitmap_info_header_init(lh_addr_of(info), width, height);
    lh_os_system_win_handle_t bitmap = CreateDIBSection(
        lh_null, lh_addr_of(info), LH_OS_SYSTEM_WIN_DIB_RGB_COLORS, lh_addr_of(bits), lh_null, 0U);

    lh_ptr_deref(pixels) = lh_ptr_rcast(lh_byte_t, bits);
    return bitmap;
}
