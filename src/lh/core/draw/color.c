/**
 * @file color.c
 * @brief One colour of the drawing format and its blend.
 */

#include <lh/core/draw/color.h>

#include <lh/core/bit/endian.h>
#include <lh/core/numeric/mul.h>

lh_u8_t
lh_draw_color_get_red(lh_u32_t color)
{
    return lh_cast_static(lh_u8_t, lh_bit_shr(color, 24));
}

lh_u8_t
lh_draw_color_get_green(lh_u32_t color)
{
    return lh_cast_static(lh_u8_t, lh_bit_shr(color, 16));
}

lh_u8_t
lh_draw_color_get_blue(lh_u32_t color)
{
    return lh_cast_static(lh_u8_t, lh_bit_shr(color, 8));
}

lh_u8_t
lh_draw_color_get_alpha(lh_u32_t color)
{
    return lh_cast_static(lh_u8_t, color);
}

lh_u32_t
lh_draw_color_from_channels(lh_u8_t red, lh_u8_t green, lh_u8_t blue, lh_u8_t alpha)
{
    return lh_bit_or(
        lh_bit_or(lh_bit_shl(lh_cast_static(lh_u32_t, red), 24),
                  lh_bit_shl(lh_cast_static(lh_u32_t, green), 16)),
        lh_bit_or(lh_bit_shl(lh_cast_static(lh_u32_t, blue), 8), lh_cast_static(lh_u32_t, alpha)));
}

lh_void
lh_draw_color_pack(lh_u32_t color, lh_byte_ptr out)
{
    /* Big-endian is exactly R, G, B, A for 0xRRGGBBAA. */
    lh_bit_pack_be32(color, out);
}

lh_u32_t
lh_draw_color_unpack(const lh_byte_ptr in)
{
    return lh_bit_unpack_be32(in);
}

lh_u8_t
lh_draw_color_mix_channel(lh_u8_t src, lh_u8_t dst, lh_u8_t alpha)
{
    const lh_u32_t a = alpha;
    return lh_cast_static(
        lh_u8_t, lh_math_div_round(lh_cast_static(lh_u32_t, src) * a +
                                       lh_cast_static(lh_u32_t, dst) * (LH_DRAW_COLOR_OPAQUE - a),
                                   LH_DRAW_COLOR_OPAQUE));
}

lh_bool_t
lh_draw_color_is_same_rgb(lh_u32_t a, lh_u32_t b)
{
    /* 0xRRGGBBAA: alpha is the low byte. */
    return lh_math_eq(lh_bit_shr(a, 8), lh_bit_shr(b, 8));
}

lh_u32_t
lh_draw_color_get_distance(lh_u32_t a, lh_u32_t b)
{
    /* A difference fits in 16 bits and its square in 32: a full 16-bit
       product, one instruction on a CPU without a 32-bit multiply (the 68000). */
    const lh_s16_t red =
        lh_cast_static(lh_s16_t, lh_draw_color_get_red(a) - lh_draw_color_get_red(b));
    const lh_s16_t green =
        lh_cast_static(lh_s16_t, lh_draw_color_get_green(a) - lh_draw_color_get_green(b));
    const lh_s16_t blue =
        lh_cast_static(lh_s16_t, lh_draw_color_get_blue(a) - lh_draw_color_get_blue(b));
    return lh_cast_static(lh_u32_t, lh_numeric_mul_s16_full(red, red) +
                                        lh_numeric_mul_s16_full(green, green) +
                                        lh_numeric_mul_s16_full(blue, blue));
}

lh_bool_t
lh_draw_color_is_mostly_opaque(lh_u32_t color)
{
    return lh_math_ge(lh_draw_color_get_alpha(color), LH_DRAW_COLOR_HALF_OPAQUE);
}

lh_u32_t
lh_draw_color_blend_over(lh_u32_t dst, lh_u32_t src)
{
    const lh_u8_t alpha = lh_draw_color_get_alpha(src);
    /* The alpha mixes like a channel whose source value is opaque. */
    const lh_u8_t out_alpha =
        lh_draw_color_mix_channel(LH_DRAW_COLOR_OPAQUE, lh_draw_color_get_alpha(dst), alpha);
    return lh_draw_color_from_channels(
        lh_draw_color_mix_channel(lh_draw_color_get_red(src), lh_draw_color_get_red(dst), alpha),
        lh_draw_color_mix_channel(lh_draw_color_get_green(src), lh_draw_color_get_green(dst),
                                  alpha),
        lh_draw_color_mix_channel(lh_draw_color_get_blue(src), lh_draw_color_get_blue(dst), alpha),
        out_alpha);
}
