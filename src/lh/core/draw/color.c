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

lh_bool_t
lh_draw_color_is_opaque(lh_u32_t color)
{
    return lh_math_eq(lh_draw_color_get_alpha(color), LH_DRAW_COLOR_OPAQUE);
}

lh_u32_t
lh_draw_color_blend_over(lh_u32_t dst, lh_u32_t src)
{
    /* Four 16-bit lanes, one per channel: a channel's share of the mix is at
       most 255 * 255, so it stays inside its lane and nothing spills into the
       next one. The whole colour is then mixed with two multiplies and no
       division, where four calls of ::lh_draw_color_mix_channel take eight
       multiplies and four divisions by 255. */
    lh_u64_t source = lh_cast_static(lh_u64_t, src);
    source = lh_bit_and(lh_bit_or(source, lh_bit_shl(source, 16)), 0x0000FFFF0000FFFFULL);
    source = lh_bit_and(lh_bit_or(source, lh_bit_shl(source, 8)), 0x00FF00FF00FF00FFULL);
    /* The alpha mixes like a channel whose source value is opaque. */
    source = lh_bit_or(source, 0xFFULL);
    lh_u64_t target = lh_cast_static(lh_u64_t, dst);
    target = lh_bit_and(lh_bit_or(target, lh_bit_shl(target, 16)), 0x0000FFFF0000FFFFULL);
    target = lh_bit_and(lh_bit_or(target, lh_bit_shl(target, 8)), 0x00FF00FF00FF00FFULL);

    const lh_u64_t alpha = lh_cast_static(lh_u64_t, lh_draw_color_get_alpha(src));
    const lh_u64_t mixed =
        source * alpha + target * (lh_cast_static(lh_u64_t, LH_DRAW_COLOR_OPAQUE) - alpha);

    /* `(mixed + 127) / 255` in every lane at once, without dividing: for a
       value below 65536 that is `(t + (t >> 8)) >> 8` with `t = mixed + 128`,
       and a lane of `mixed + 128` is at most 65153, so it cannot carry. */
    const lh_u64_t t = mixed + 0x0080008000800080ULL;
    const lh_u64_t rounded = t + lh_bit_and(lh_bit_shr(t, 8), 0x00FF00FF00FF00FFULL);
    const lh_u64_t lanes = lh_bit_and(lh_bit_shr(rounded, 8), 0x00FF00FF00FF00FFULL);

    /* The lanes back into four bytes: `0xRRGGBBAA` again. */
    const lh_u64_t pairs =
        lh_bit_and(lh_bit_or(lanes, lh_bit_shr(lanes, 8)), 0x0000FFFF0000FFFFULL);
    return lh_cast_static(lh_u32_t,
                          lh_bit_and(lh_bit_or(pairs, lh_bit_shr(pairs, 16)), 0xFFFFFFFFULL));
}
