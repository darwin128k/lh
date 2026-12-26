/**
 * @file shape.c
 * @brief Implementation of `lh/os/system/posix/window/shape.h`.
 */

#include <lh/os/system/posix/window/shape.h>

lh_usize_t
lh_os_system_posix_shape_rows(lh_os_system_posix_xrectangle_t *rows, lh_usize_t capacity,
                              const lh_os_window_surface_t *surface)
{
    const lh_u32_t width = lh_os_window_surface_get_width(surface);
    const lh_u32_t height = lh_os_window_surface_get_height(surface);
    const lh_usize_t stride = lh_os_window_surface_get_stride(surface);
    const lh_byte_t *row = lh_os_window_surface_get_pixels(surface);
    lh_usize_t count = 0U;
    /* The only run of the row above, or an empty one. */
    lh_u32_t above_from = 0U;
    lh_u32_t above_to = 0U;

    for (lh_u32_t y = 0U; y < height; ++y)
    {
        lh_u32_t from = 0U;
        lh_u32_t to = 0U;
        lh_u32_t runs = 0U;

        for (lh_u32_t x = 0U; x < width;)
        {
            if (row[lh_cast_static(lh_usize_t, x) * 4U + 3U] == 0U)
            {
                ++x;
                continue;
            }
            from = x;
            while (x < width && row[lh_cast_static(lh_usize_t, x) * 4U + 3U] != 0U)
            {
                ++x;
            }
            to = x;
            ++runs;
            if (count < capacity)
            {
                rows[count].x = lh_cast_static(short, from);
                rows[count].y = lh_cast_static(short, y);
                rows[count].width = lh_cast_static(unsigned short, to - from);
                rows[count].height = 1U;
            }
            ++count;
        }
        if (runs == 1U && from == above_from && to == above_to)
        {
            --count;
            if (count <= capacity && count > 0U)
            {
                ++rows[count - 1U].height;
            }
        }
        above_from = runs == 1U ? from : 0U;
        above_to = runs == 1U ? to : 0U;
        row += stride;
    }
    return count;
}
