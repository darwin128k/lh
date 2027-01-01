/**
 * @file color.c
 * @brief One colour of the drawing format and its blend.
 */

#include <lh/core/draw/color.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* Independent integer reference for Porter-Duff source-over, using straight RGBA. */
lh_u32_t
color_reference_blend(lh_u32_t dst, lh_u32_t src)
{
    const lh_u32_t sa = src & 255U;
    const lh_u32_t da = dst & 255U;
    if (sa == 0U)
    {
        return dst;
    }
    const lh_u32_t sw = sa * 255U;
    const lh_u32_t dw = da * (255U - sa);
    const lh_u32_t sum = sw + dw;
    lh_u32_t result = (sum + 127U) / 255U;
    for (unsigned shift = 8U; shift <= 24U; shift += 8U)
    {
        const lh_u32_t sc = (src >> shift) & 255U;
        const lh_u32_t dc = (dst >> shift) & 255U;
        result |= ((sc * sw + dc * dw + sum / 2U) / sum) << shift;
    }
    return result;
}

lh_void
draw_color_channels_come_out_of_0x_rrggbbaa_and_go_back_in(lh_test_t *test)
{
    const lh_u32_t color = 0x11223344U;

    lh_test_check_eq(test, lh_draw_color_get_red(color), 0x11u);
    lh_test_check_eq(test, lh_draw_color_get_green(color), 0x22u);
    lh_test_check_eq(test, lh_draw_color_get_blue(color), 0x33u);
    lh_test_check_eq(test, lh_draw_color_get_alpha(color), 0x44u);
    lh_test_check_eq(test, lh_draw_color_from_channels(0x11U, 0x22U, 0x33U, 0x44U), color);
}

lh_void
draw_color_is_stored_as_r_g_b_a_on_every_cpu(lh_test_t *test)
{
    lh_byte_t out[LH_DRAW_COLOR_PACKED_SIZE];
    lh_draw_color_pack(0x11223344U, out);

    lh_test_check_block_eq(test, lh_test_block_from(out, sizeof(out)),
                           (lh_test_block_of(0x11, 0x22, 0x33, 0x44)));
    lh_test_check_eq(test, lh_draw_color_unpack(out), 0x11223344U);
}

lh_void
draw_color_a_channel_mixes_rounded_to_nearest(lh_test_t *test)
{
    lh_test_check_eq(test, lh_draw_color_mix_channel(200U, 100U, 255U), 200u);
    lh_test_check_eq(test, lh_draw_color_mix_channel(200U, 100U, 0U), 100u);
    lh_test_check_eq(test, lh_draw_color_mix_channel(255U, 0U, 128U), 128u); /* 32640 / 255 = 128 */
    lh_test_check_eq(test, lh_draw_color_mix_channel(0U, 255U, 128U), 127u); /* 32385 / 255 = 127 */
    lh_test_check_eq(test, lh_draw_color_mix_channel(1U, 0U, 127U), 0u); /* 127 / 255 rounds to 0 */
    lh_test_check_eq(test, lh_draw_color_mix_channel(1U, 0U, 128U), 1u); /* 128 / 255 rounds to 1 */
}

lh_void
draw_color_is_the_same_rgb_whatever_the_alpha(lh_test_t *test)
{
    lh_test_check(test, lh_draw_color_is_same_rgb(0x123456FFU, 0x12345600U));
    lh_test_check(test, !lh_draw_color_is_same_rgb(0x123456FFU, 0x123457FFU));
    lh_test_check(test, !lh_draw_color_is_same_rgb(0x123456FFU, 0x133456FFU));
}

lh_void
draw_color_is_mostly_opaque_from_half_alpha(lh_test_t *test)
{
    lh_test_check(test, lh_draw_color_is_mostly_opaque(0x000000FFU));
    lh_test_check(test, lh_draw_color_is_mostly_opaque(0x00000080U));
    lh_test_check(test, !lh_draw_color_is_mostly_opaque(0x0000007FU));
    lh_test_check(test, !lh_draw_color_is_mostly_opaque(0xFFFFFF00U));
}

lh_void
draw_color_is_opaque_only_at_full_alpha(lh_test_t *test)
{
    lh_test_check(test, lh_draw_color_is_opaque(0x000000FFU));
    lh_test_check(test, lh_draw_color_is_opaque(0x123456FFU));
    lh_test_check(test, !lh_draw_color_is_opaque(0x123456FEU));
    lh_test_check(test, !lh_draw_color_is_opaque(0xFFFFFF80U));
    lh_test_check(test, !lh_draw_color_is_opaque(0xFFFFFF00U));
}

lh_void
draw_color_blend_over_is_source_over_with_straight_alpha(lh_test_t *test)
{
    const lh_u32_t white = 0xFFFFFFFFU;

    lh_test_check_eq(test, lh_draw_color_blend_over(white, 0xFF0000FFU), 0xFF0000FFU);
    lh_test_check_eq(test, lh_draw_color_blend_over(white, 0xFF000000U), white);
    lh_test_check_eq(test, lh_draw_color_blend_over(white, 0xFF000080U), 0xFF7F7FFFU);
    /* Over nothing, the colour stays and the alpha is the source's. */
    lh_test_check_eq(test, lh_draw_color_blend_over(0x00000000U, 0xFF000080U), 0xFF000080U);
    lh_test_check_eq(test, lh_draw_color_blend_over(0xABCDE000U, 0xFF000080U), 0xFF000080U);
    lh_test_check_eq(test, lh_draw_color_blend_over(0x0000FF80U, 0xFF000080U), 0xAA0055C0U);
    lh_test_check_eq(test, lh_draw_color_blend_over(0x00FF0080U, 0xFF000000U), 0x00FF0080U);
}

lh_void
draw_color_blend_over_mixes_the_four_channels_at_once(lh_test_t *test)
{
    /* Exhaust the opaque destination fast path for all channel values. */
    for (lh_u32_t alpha = 0U; alpha < 256U; ++alpha)
    {
        for (lh_u32_t source = 0U; source < 256U; ++source)
        {
            for (lh_u32_t target = 0U; target < 256U; ++target)
            {
                const lh_u32_t src = lh_draw_color_from_channels((lh_u8_t)source, (lh_u8_t)source,
                                                                 (lh_u8_t)source, (lh_u8_t)alpha);
                const lh_u32_t dst = lh_draw_color_from_channels((lh_u8_t)target, (lh_u8_t)target,
                                                                 (lh_u8_t)target, 255U);

                lh_test_at(test, alpha);
                lh_test_at(test, source);
                lh_test_at(test, target);
                lh_test_require_eq(test, lh_draw_color_blend_over(dst, src),
                                   color_reference_blend(dst, src));
            }
        }
    }
}

lh_void
draw_color_blend_over_is_the_same_for_any_pair_of_colours(lh_test_t *test)
{
    /* Channels that differ from each other, from a fixed sequence. */
    lh_u32_t state = 20261204U;
    for (lh_u32_t i = 0U; i < 200000U; ++i)
    {
        state = state * 1664525U + 1013904223U;
        const lh_u32_t src = state;
        state = state * 1664525U + 1013904223U;
        const lh_u32_t dst = state;

        lh_test_at(test, src);
        lh_test_at(test, dst);
        lh_test_require_eq(test, lh_draw_color_blend_over(dst, src),
                           color_reference_blend(dst, src));
    }
}

lh_void
draw_color_all_source_and_destination_opacities_match_independent_reference(lh_test_t *test)
{
    for (lh_u32_t sa = 0U; sa < 256U; ++sa)
    {
        for (lh_u32_t da = 0U; da < 256U; ++da)
        {
            const lh_u32_t src = 0xFF268000U | sa;
            const lh_u32_t dst = 0xABCDEF00U | da;
            lh_test_at(test, sa);
            lh_test_at(test, da);
            lh_test_require_eq(test, lh_draw_color_blend_over(dst, src),
                               color_reference_blend(dst, src));
        }
    }
}

lh_void
draw_color_weighted_mix_preserves_channels_and_rounds_once(lh_test_t *test)
{
    lh_test_check_eq(test, lh_draw_color_mix_weighted_channel(255U, 0U, 32640U, 16256U), 170U);
    lh_test_check_eq(test, lh_draw_color_mix_weighted_channel(17U, 181U, 0U, 65535U), 181U);
    lh_test_check_eq(test, lh_draw_color_mix_weighted_channel(17U, 181U, 65535U, 0U), 17U);
    lh_test_check_eq(test, lh_draw_color_mix_weighted_channel(1U, 0U, 65535U, 65535U), 1U);
}

lh_void
draw_color_premultiplied_channels_are_their_share_of_the_alpha(lh_test_t *test)
{
    /* Opaque is left alone. */
    lh_test_check_eq(test, lh_draw_color_premultiply(0x336699FFU), 0x336699FFU);
    /* Transparent has no colour. */
    lh_test_check_eq(test, lh_draw_color_premultiply(0x33669900U), 0U);
    lh_test_check_eq(test, lh_draw_color_premultiply(0xFF000080U), 0x80000080U);
    for (lh_u32_t alpha = 0U; alpha < 256U; ++alpha)
    {
        for (lh_u32_t value = 0U; value < 256U; ++value)
        {
            const lh_u32_t color =
                lh_draw_color_premultiply((value << 24U) | (value << 16U) | (value << 8U) | alpha);
            const lh_u32_t want = (value * alpha + 127U) / 255U;

            lh_test_at(test, value);
            lh_test_at(test, alpha);
            lh_test_require_eq(test, color, (want << 24U) | (want << 16U) | (want << 8U) | alpha);
        }
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_color, channels_come_out_of_0x_rrggbbaa_and_go_back_in),
    lh_test_entry_of(draw_color, is_stored_as_r_g_b_a_on_every_cpu),
    lh_test_entry_of(draw_color, a_channel_mixes_rounded_to_nearest),
    lh_test_entry_of(draw_color, is_the_same_rgb_whatever_the_alpha),
    lh_test_entry_of(draw_color, is_mostly_opaque_from_half_alpha),
    lh_test_entry_of(draw_color, is_opaque_only_at_full_alpha),
    lh_test_entry_of(draw_color, blend_over_is_source_over_with_straight_alpha),
    lh_test_entry_of(draw_color, blend_over_mixes_the_four_channels_at_once),
    lh_test_entry_of(draw_color, blend_over_is_the_same_for_any_pair_of_colours),
    lh_test_entry_of(draw_color, all_source_and_destination_opacities_match_independent_reference),
    lh_test_entry_of(draw_color, weighted_mix_preserves_channels_and_rounds_once),
    lh_test_entry_of(draw_color, premultiplied_channels_are_their_share_of_the_alpha),
};

const lh_test_list_t lh_core_draw_color_tests = lh_test_list_initializer(entries);
