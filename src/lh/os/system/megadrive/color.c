/**
 * @file color.c
 * @brief LH's colours as CRAM words.
 */

#include <lh/os/system/megadrive/color.h>

#include <lh/core/draw/color.h>

lh_u16_t
lh_os_system_megadrive_color_to_cram(lh_u32_t color)
{
    /* Each channel's top three bits, at bits 1-3, 5-7 and 9-11. */
    const lh_u16_t red = lh_bit_shr(lh_draw_color_get_red(color), 5);
    const lh_u16_t green = lh_bit_shr(lh_draw_color_get_green(color), 5);
    const lh_u16_t blue = lh_bit_shr(lh_draw_color_get_blue(color), 5);
    return lh_cast_static(lh_u16_t, lh_bit_or(lh_bit_or(lh_bit_shl(red, 1), lh_bit_shl(green, 5)),
                                              lh_bit_shl(blue, 9)));
}
