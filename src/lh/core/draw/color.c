/**
 * @file color.c
 * @brief One colour of the drawing format and its blend.
 */

#include <lh/core/draw/color.h>

#include <lh/core/bit/endian.h>
#include <lh/core/bit/lanes.h>
#include <lh/core/numeric/mul.h>
#include <lh/core/util/return.h>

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
lh_draw_color_mix_weighted_channel(lh_u8_t src, lh_u8_t dst, lh_u16_t src_weight,
                                   lh_u16_t dst_weight)
{
    const lh_u32_t numerator =
        lh_numeric_mul_u16_full(src, src_weight) + lh_numeric_mul_u16_full(dst, dst_weight);
    const lh_u32_t denominator = lh_cast_static(lh_u32_t, src_weight) + dst_weight;
    return lh_cast_static(lh_u8_t, lh_math_div_round(numerator, denominator));
}

lh_u8_t
lh_draw_color_mix_channel(lh_u8_t src, lh_u8_t dst, lh_u8_t alpha)
{
    return lh_draw_color_mix_weighted_channel(src, dst, alpha, LH_DRAW_COLOR_OPAQUE - alpha);
}

lh_bool_t
lh_draw_color_is_same_rgb(lh_u32_t a, lh_u32_t b)
{
    /* 0xRRGGBBAA: alpha is the low byte. Masking the XOR avoids shifting each
       colour right by 8 on every palette entry (clr.b on 68000). */
    return lh_bit_disjoint(lh_bit_xor(a, b),
                           lh_bit_not(lh_cast_static(lh_u32_t, LH_DRAW_COLOR_OPAQUE)));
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
    const lh_u8_t src_alpha = lh_draw_color_get_alpha(src);
    const lh_u8_t dst_alpha = lh_draw_color_get_alpha(dst);
    if (src_alpha == 0U)
    {
        return dst;
    }
    if (src_alpha == LH_DRAW_COLOR_OPAQUE || dst_alpha == 0U)
    {
        return src;
    }

    /* Straight RGB must be normalized by the resulting alpha, not treated
       as if a partly transparent destination covered the whole pixel. */
    if (dst_alpha != LH_DRAW_COLOR_OPAQUE)
    {
        const lh_u16_t src_weight =
            lh_cast_static(lh_u16_t, lh_numeric_mul_u16_full(src_alpha, LH_DRAW_COLOR_OPAQUE));
        const lh_u16_t dst_weight = lh_cast_static(
            lh_u16_t, lh_numeric_mul_u16_full(dst_alpha, LH_DRAW_COLOR_OPAQUE - src_alpha));
        const lh_u32_t sum = lh_cast_static(lh_u32_t, src_weight) + dst_weight;
        return lh_draw_color_from_channels(
            lh_draw_color_mix_weighted_channel(lh_draw_color_get_red(src),
                                               lh_draw_color_get_red(dst), src_weight, dst_weight),
            lh_draw_color_mix_weighted_channel(
                lh_draw_color_get_green(src), lh_draw_color_get_green(dst), src_weight, dst_weight),
            lh_draw_color_mix_weighted_channel(lh_draw_color_get_blue(src),
                                               lh_draw_color_get_blue(dst), src_weight, dst_weight),
            lh_cast_static(lh_u8_t, lh_math_div_round(sum, LH_DRAW_COLOR_OPAQUE)));
    }

    /* Opaque destination: retain the original fast lane blend. */
#if LH_COMPILER_ARCH < LH_COMPILER_ARCH_64
    /* Same rounding as the 64-bit lane path below, without invoking __muldi3 on
       8/16/32-bit CPUs that have no 64-bit hardware multiply. */
    const lh_u16_t alpha = lh_cast_static(lh_u16_t, src_alpha);
    const lh_u16_t weight = lh_cast_static(lh_u16_t, LH_DRAW_COLOR_OPAQUE) - alpha;
    const lh_u16_t rounding = 0x0080U;
    const lh_u8_t red = lh_bit_lanes_div_255_rounded_u16(lh_cast_static(
        lh_u16_t, lh_numeric_mul_u16_full(lh_draw_color_get_red(src), alpha) +
                      lh_numeric_mul_u16_full(lh_draw_color_get_red(dst), weight) + rounding));
    const lh_u8_t green = lh_bit_lanes_div_255_rounded_u16(lh_cast_static(
        lh_u16_t, lh_numeric_mul_u16_full(lh_draw_color_get_green(src), alpha) +
                      lh_numeric_mul_u16_full(lh_draw_color_get_green(dst), weight) + rounding));
    const lh_u8_t blue = lh_bit_lanes_div_255_rounded_u16(lh_cast_static(
        lh_u16_t, lh_numeric_mul_u16_full(lh_draw_color_get_blue(src), alpha) +
                      lh_numeric_mul_u16_full(lh_draw_color_get_blue(dst), weight) + rounding));
    return lh_draw_color_from_channels(red, green, blue, LH_DRAW_COLOR_OPAQUE);
#else
    /* Four 16-bit lanes, one per channel: a channel's share of the mix is at
       most 255 * 255, so it stays inside its lane and nothing spills into the
       next one. The whole colour is then mixed with two multiplies and no
       division, where four calls of ::lh_draw_color_mix_channel take eight
       multiplies and four divisions by 255. The lanes are the bricks of
       lh/core/bit/lanes.h, the same ones lh/core/draw/span.h mixes a whole row
       of pixels with. */
    const lh_u64_t alpha = lh_cast_static(lh_u64_t, src_alpha);
    /* The alpha mixes like a channel whose source value is opaque, and it is
       lane 0: the lowest byte of `0xRRGGBBAA`. */
    const lh_u64_t source = lh_bit_or(lh_bit_lanes_widen_u32(src), 0xFFULL);
    const lh_u64_t target = lh_bit_lanes_widen_u32(dst);
    const lh_u64_t lanes = lh_bit_lanes_div_255_round(
        source * alpha + target * (lh_cast_static(lh_u64_t, LH_DRAW_COLOR_OPAQUE) - alpha));

    return lh_bit_lanes_narrow_u32(lanes);
#endif
}

lh_u32_t
lh_draw_color_premultiply(lh_u32_t color)
{
    const lh_u8_t alpha = lh_draw_color_get_alpha(color);

    lh_return_if(alpha == LH_DRAW_COLOR_OPAQUE, color);
    lh_return_if(alpha == 0U, 0U);
    return lh_draw_color_from_channels(
        lh_draw_color_mix_channel(lh_draw_color_get_red(color), 0U, alpha),
        lh_draw_color_mix_channel(lh_draw_color_get_green(color), 0U, alpha),
        lh_draw_color_mix_channel(lh_draw_color_get_blue(color), 0U, alpha), alpha);
}

lh_u32_t
lh_draw_color_from_ycbcr(lh_u8_t y, lh_u8_t cb, lh_u8_t cr)
{
    const lh_s32_t ys = lh_cast_static(lh_s32_t, y);
    const lh_s32_t cbs = lh_cast_static(lh_s32_t, cb) - 128;
    const lh_s32_t crs = lh_cast_static(lh_s32_t, cr) - 128;

    const lh_s32_t r = lh_math_clamp(ys + ((91881 * crs + 32768) >> 16), 0, 255);
    const lh_s32_t g = lh_math_clamp(ys - ((22554 * cbs + 46802 * crs + 32768) >> 16), 0, 255);
    const lh_s32_t b = lh_math_clamp(ys + ((116130 * cbs + 32768) >> 16), 0, 255);

    return lh_draw_color_from_channels(lh_cast_static(lh_u8_t, r), lh_cast_static(lh_u8_t, g),
                                       lh_cast_static(lh_u8_t, b), LH_DRAW_COLOR_OPAQUE);
}
