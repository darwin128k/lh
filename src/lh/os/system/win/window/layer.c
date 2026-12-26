/**
 * @file layer.c
 * @brief Implementation of `lh/os/system/win/window/layer.h`.
 */

#include <lh/os/system/win/window/layer.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/draw/color.h>
#include <lh/core/memory.h>
#include <lh/core/util/return.h>
#include <lh/os/system/win/window/dib.h>

lh_bool_t
lh_os_system_win_layer_try_resize(lh_os_system_win_layer_t *self, int width, int height)
{
    lh_assert_runtime_ref(self);
    lh_return_if(lh_null_ne(self->bitmap) && self->width == width && self->height == height,
                 lh_bool_true);
    lh_os_system_win_layer_deinit(self);
    self->dc = CreateCompatibleDC(lh_null);
    lh_return_if(lh_null_eq(self->dc), lh_bool_false);
    self->bitmap = lh_os_system_win_dib_create(width, height, lh_addr_of(self->pixels));
    if (lh_null_eq(self->bitmap))
    {
        lh_os_system_win_layer_deinit(self);
        return lh_bool_false;
    }
    self->previous = SelectObject(self->dc, self->bitmap);
    self->width = width;
    self->height = height;
    return lh_bool_true;
}

lh_void
lh_os_system_win_layer_copy(lh_os_system_win_layer_t *self, const lh_os_window_surface_t *surface,
                            int x0, int y0, int x1, int y1)
{
    lh_assert_runtime_ref(self);
    const lh_usize_t source_stride = lh_os_window_surface_get_stride(surface);
    const lh_usize_t target_stride = lh_type_cast(lh_usize_t, self->width) * 4U;
    const lh_usize_t offset = lh_type_cast(lh_usize_t, x0) * 4U;

    for (int y = y0; y < y1; ++y)
    {
        const lh_byte_t *source = lh_os_window_surface_get_pixels(surface) +
                                  lh_type_cast(lh_usize_t, y) * source_stride + offset;
        lh_byte_t *target = self->pixels + lh_type_cast(lh_usize_t, y) * target_stride + offset;

        for (int x = x0; x < x1; ++x)
        {
            const lh_u32_t color = lh_draw_color_premultiply(
                lh_draw_color_from_channels(source[0], source[1], source[2], source[3]));

            target[0] = lh_draw_color_get_blue(color);
            target[1] = lh_draw_color_get_green(color);
            target[2] = lh_draw_color_get_red(color);
            target[3] = lh_draw_color_get_alpha(color);
            source += 4U;
            target += 4U;
        }
    }
}

lh_bool_t
lh_os_system_win_layer_show(const lh_os_system_win_layer_t *self, lh_os_system_win_hwnd_t hwnd)
{
    lh_assert_runtime_ref(self);
    lh_os_system_win_size_t size;
    lh_os_system_win_point_t from = {0, 0};
    lh_os_system_win_blendfunction_t blend = {0U, 0U, LH_DRAW_COLOR_OPAQUE,
                                              LH_OS_SYSTEM_WIN_AC_SRC_ALPHA};

    size.cx = self->width;
    size.cy = self->height;
    return lh_type_cast(lh_bool_t,
                        UpdateLayeredWindow(hwnd, lh_null, lh_null, lh_addr_of(size), self->dc,
                                            lh_addr_of(from), 0U, lh_addr_of(blend),
                                            LH_OS_SYSTEM_WIN_ULW_ALPHA) != LH_OS_SYSTEM_WIN_FALSE);
}

lh_void
lh_os_system_win_layer_deinit(lh_os_system_win_layer_t *self)
{
    lh_assert_runtime_ref(self);
    if (lh_null_ne(self->previous))
    {
        SelectObject(self->dc, self->previous);
    }
    if (lh_null_ne(self->bitmap))
    {
        DeleteObject(self->bitmap);
    }
    if (lh_null_ne(self->dc))
    {
        DeleteDC(self->dc);
    }
    lh_memory_set(self, sizeof(lh_ptr_deref(self)), 0);
}
