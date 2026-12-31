/**
 * @file decode.c
 * @brief Implementation of `lh/core/draw/image/decode.h`.
 */

#include <lh/core/draw/image/decode.h>

#include <lh/core/char/map.h>
#include <lh/core/draw/bmp.h>
#include <lh/core/draw/jpeg.h>
#include <lh/core/draw/png.h>
#include <lh/core/memory/std.h>
#include <lh/core/util/return.h>

lh_draw_image_format_t
lh_draw_image_detect_format(const lh_byte_t *data, lh_usize_t size)
{
    static const lh_byte_t png_sig[8] = {0x89U, 0x50U, 0x4EU, 0x47U, 0x0DU, 0x0AU, 0x1AU, 0x0AU};
    lh_return_if(lh_null_eq(data) || size < 2U, lh_draw_image_format_unknown);

    if (data[0] == lh_cast_static(lh_byte_t, lh_char_map_capital_b) &&
        data[1] == lh_cast_static(lh_byte_t, lh_char_map_capital_m))
    {
        return lh_draw_image_format_bmp;
    }
    if (data[0] == 0xFFU && data[1] == 0xD8U)
    {
        return lh_draw_image_format_jpeg;
    }
    if (size >= 8U && lh_memory_std_compare(data, png_sig, 8U) == 0)
    {
        return lh_draw_image_format_png;
    }
    return lh_draw_image_format_unknown;
}

lh_bool_t
lh_draw_image_try_probe_any(const lh_byte_t *data, lh_usize_t size,
                            lh_draw_image_format_t *out_format, lh_u32_t *out_width,
                            lh_u32_t *out_height)
{
    const lh_draw_image_format_t fmt = lh_draw_image_detect_format(data, size);
    lh_bool_t ok = lh_bool_false;
    switch (fmt)
    {
    case lh_draw_image_format_bmp:
        ok = lh_draw_bmp_try_probe(data, size, out_width, out_height);
        break;
    case lh_draw_image_format_png:
        ok = lh_draw_png_try_probe(data, size, out_width, out_height);
        break;
    case lh_draw_image_format_jpeg:
        ok = lh_draw_jpeg_try_probe(data, size, out_width, out_height);
        break;
    default:
        return lh_bool_false;
    }
    if (ok && lh_null_ne(out_format))
    {
        *out_format = fmt;
    }
    return ok;
}

lh_bool_t
lh_draw_image_try_decode_any(const lh_byte_t *data, lh_usize_t size, lh_byte_t *out_rgba,
                             lh_usize_t out_capacity, lh_draw_image_format_t *out_format,
                             lh_u32_t *out_width, lh_u32_t *out_height)
{
    const lh_draw_image_format_t fmt = lh_draw_image_detect_format(data, size);
    lh_bool_t ok = lh_bool_false;
    switch (fmt)
    {
    case lh_draw_image_format_bmp:
        ok = lh_draw_bmp_try_decode(data, size, out_rgba, out_capacity, out_width, out_height);
        break;
    case lh_draw_image_format_png:
        ok = lh_draw_png_try_decode(data, size, out_rgba, out_capacity, out_width, out_height);
        break;
    case lh_draw_image_format_jpeg:
        ok = lh_draw_jpeg_try_decode(data, size, out_rgba, out_capacity, out_width, out_height);
        break;
    default:
        return lh_bool_false;
    }
    if (ok && lh_null_ne(out_format))
    {
        *out_format = fmt;
    }
    return ok;
}
