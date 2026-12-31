/**
 * @file icon.c
 * @brief Implementation of `lh/os/system/win/window/icon.h`.
 */

#include <lh/os/system/win/window/icon.h>

#include <lh/core/draw/image/scale.h>
#include <lh/core/memory.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/return.h>
#include <lh/os/system/win/window/dib.h>

lh_os_system_win_handle_t
lh_os_system_win_icon_create(const lh_os_window_surface_t *surface, int size)
{
    const lh_u32_t side = lh_type_cast(lh_u32_t, size);
    lh_byte_t *pixels = lh_null;
    lh_os_system_win_handle_t color = lh_os_system_win_dib_create(size, size, lh_addr_of(pixels));

    lh_return_if(lh_null_eq(color), lh_null);
    /* Rows of whole 16-bit words, as a 1-bit bitmap has them. All zero is "opaque", and
       is looked at only by what does not know alpha. */
    lh_ptr mask_bits =
        lh_runtime_allocator_alloc_zero(side, lh_type_cast(lh_usize_t, (side + 15U) / 16U) * 2U);
    lh_os_system_win_handle_t mask = CreateBitmap(size, size, 1U, 1U, mask_bits);

    lh_runtime_allocator_free(mask_bits);
    lh_draw_image_t image;
    lh_draw_target_t target;

    lh_draw_image_init(lh_addr_of(image), lh_os_window_surface_get_pixels(surface),
                       lh_os_window_surface_get_width(surface),
                       lh_os_window_surface_get_height(surface),
                       lh_os_window_surface_get_stride(surface));
    lh_draw_target_init(lh_addr_of(target), pixels, side, side,
                        lh_type_cast(lh_usize_t, side) * 4U);
    lh_os_system_win_handle_t icon = lh_null;

    if (lh_null_ne(mask) && lh_draw_image_try_scale(lh_addr_of(image), lh_addr_of(target)))
    {
        lh_os_system_win_iconinfo_t info;

        for (lh_usize_t i = 0U; i < lh_type_cast(lh_usize_t, side) * side; ++i)
        {
            const lh_byte_t red = pixels[i * 4U];

            pixels[i * 4U] = pixels[i * 4U + 2U];
            pixels[i * 4U + 2U] = red;
        }
        lh_memory_set(lh_addr_of(info), sizeof(info), 0);
        info.is_icon = LH_OS_SYSTEM_WIN_TRUE;
        info.mask = mask;
        info.color = color;
        icon = CreateIconIndirect(lh_addr_of(info));
    }
    if (lh_null_ne(mask))
    {
        DeleteObject(mask);
    }
    DeleteObject(color);
    return icon;
}
