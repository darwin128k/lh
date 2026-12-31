/**
 * @file color.cpp
 * @brief One colour of the drawing format and its blend.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/color.h>

#include <vector>

namespace
{

/* Independent integer reference for Porter-Duff source-over, using straight RGBA. */
lh_u32_t
reference_blend(lh_u32_t dst, lh_u32_t src)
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

} // namespace

TEST(draw_color, channels_come_out_of_0xRRGGBBAA_and_go_back_in)
{
    const lh_u32_t color = 0x11223344U;

    EXPECT_EQ(lh_draw_color_get_red(color), 0x11u);
    EXPECT_EQ(lh_draw_color_get_green(color), 0x22u);
    EXPECT_EQ(lh_draw_color_get_blue(color), 0x33u);
    EXPECT_EQ(lh_draw_color_get_alpha(color), 0x44u);
    EXPECT_EQ(lh_draw_color_from_channels(0x11U, 0x22U, 0x33U, 0x44U), color);
}

TEST(draw_color, is_stored_as_r_g_b_a_on_every_cpu)
{
    lh_byte_t out[LH_DRAW_COLOR_PACKED_SIZE];
    lh_draw_color_pack(0x11223344U, out);

    EXPECT_EQ(std::vector<lh_byte_t>(out, out + sizeof(out)),
              (std::vector<lh_byte_t>{0x11, 0x22, 0x33, 0x44}));
    EXPECT_EQ(lh_draw_color_unpack(out), 0x11223344U);
}

TEST(draw_color, a_channel_mixes_rounded_to_nearest)
{
    EXPECT_EQ(lh_draw_color_mix_channel(200U, 100U, 255U), 200u);
    EXPECT_EQ(lh_draw_color_mix_channel(200U, 100U, 0U), 100u);
    EXPECT_EQ(lh_draw_color_mix_channel(255U, 0U, 128U), 128u); /* 32640 / 255 = 128 */
    EXPECT_EQ(lh_draw_color_mix_channel(0U, 255U, 128U), 127u); /* 32385 / 255 = 127 */
    EXPECT_EQ(lh_draw_color_mix_channel(1U, 0U, 127U), 0u);     /* 127 / 255 rounds to 0 */
    EXPECT_EQ(lh_draw_color_mix_channel(1U, 0U, 128U), 1u);     /* 128 / 255 rounds to 1 */
}

TEST(draw_color, is_the_same_rgb_whatever_the_alpha)
{
    EXPECT_TRUE(lh_draw_color_is_same_rgb(0x123456FFU, 0x12345600U));
    EXPECT_FALSE(lh_draw_color_is_same_rgb(0x123456FFU, 0x123457FFU));
    EXPECT_FALSE(lh_draw_color_is_same_rgb(0x123456FFU, 0x133456FFU));
}

TEST(draw_color, is_mostly_opaque_from_half_alpha)
{
    EXPECT_TRUE(lh_draw_color_is_mostly_opaque(0x000000FFU));
    EXPECT_TRUE(lh_draw_color_is_mostly_opaque(0x00000080U));
    EXPECT_FALSE(lh_draw_color_is_mostly_opaque(0x0000007FU));
    EXPECT_FALSE(lh_draw_color_is_mostly_opaque(0xFFFFFF00U));
}

TEST(draw_color, is_opaque_only_at_full_alpha)
{
    EXPECT_TRUE(lh_draw_color_is_opaque(0x000000FFU));
    EXPECT_TRUE(lh_draw_color_is_opaque(0x123456FFU));
    EXPECT_FALSE(lh_draw_color_is_opaque(0x123456FEU));
    EXPECT_FALSE(lh_draw_color_is_opaque(0xFFFFFF80U));
    EXPECT_FALSE(lh_draw_color_is_opaque(0xFFFFFF00U));
}

TEST(draw_color, blend_over_is_source_over_with_straight_alpha)
{
    const lh_u32_t white = 0xFFFFFFFFU;

    EXPECT_EQ(lh_draw_color_blend_over(white, 0xFF0000FFU), 0xFF0000FFU);
    EXPECT_EQ(lh_draw_color_blend_over(white, 0xFF000000U), white);
    EXPECT_EQ(lh_draw_color_blend_over(white, 0xFF000080U), 0xFF7F7FFFU);
    /* Over nothing, the colour stays and the alpha is the source's. */
    EXPECT_EQ(lh_draw_color_blend_over(0x00000000U, 0xFF000080U), 0xFF000080U);
    EXPECT_EQ(lh_draw_color_blend_over(0xABCDE000U, 0xFF000080U), 0xFF000080U);
    EXPECT_EQ(lh_draw_color_blend_over(0x0000FF80U, 0xFF000080U), 0xAA0055C0U);
    EXPECT_EQ(lh_draw_color_blend_over(0x00FF0080U, 0xFF000000U), 0x00FF0080U);
}

TEST(draw_color, blend_over_mixes_the_four_channels_at_once)
{
    /* Exhaust the opaque destination fast path for all channel values. */
    for (lh_u32_t alpha = 0U; alpha < 256U; ++alpha)
    {
        for (lh_u32_t source = 0U; source < 256U; ++source)
        {
            for (lh_u32_t target = 0U; target < 256U; ++target)
            {
                const lh_u32_t src = lh_draw_color_from_channels(
                    static_cast<lh_u8_t>(source), static_cast<lh_u8_t>(source),
                    static_cast<lh_u8_t>(source), static_cast<lh_u8_t>(alpha));
                const lh_u32_t dst = lh_draw_color_from_channels(
                    static_cast<lh_u8_t>(target), static_cast<lh_u8_t>(target),
                    static_cast<lh_u8_t>(target), 255U);

                ASSERT_EQ(lh_draw_color_blend_over(dst, src), reference_blend(dst, src))
                    << "alpha " << alpha << ", source " << source << ", target " << target;
            }
        }
    }
}

TEST(draw_color, blend_over_is_the_same_for_any_pair_of_colours)
{
    /* Channels that differ from each other, from a fixed sequence. */
    lh_u32_t state = 20261204U;
    for (lh_u32_t i = 0U; i < 200000U; ++i)
    {
        state = state * 1664525U + 1013904223U;
        const lh_u32_t src = state;
        state = state * 1664525U + 1013904223U;
        const lh_u32_t dst = state;

        ASSERT_EQ(lh_draw_color_blend_over(dst, src), reference_blend(dst, src))
            << "src " << src << ", dst " << dst;
    }
}

TEST(draw_color, all_source_and_destination_opacities_match_independent_reference)
{
    for (lh_u32_t sa = 0U; sa < 256U; ++sa)
    {
        for (lh_u32_t da = 0U; da < 256U; ++da)
        {
            const lh_u32_t src = 0xFF268000U | sa;
            const lh_u32_t dst = 0xABCDEF00U | da;
            ASSERT_EQ(lh_draw_color_blend_over(dst, src), reference_blend(dst, src))
                << "source alpha " << sa << ", destination alpha " << da;
        }
    }
}

TEST(draw_color, weighted_mix_preserves_channels_and_rounds_once)
{
    EXPECT_EQ(lh_draw_color_mix_weighted_channel(255U, 0U, 32640U, 16256U), 170U);
    EXPECT_EQ(lh_draw_color_mix_weighted_channel(17U, 181U, 0U, 65535U), 181U);
    EXPECT_EQ(lh_draw_color_mix_weighted_channel(17U, 181U, 65535U, 0U), 17U);
    EXPECT_EQ(lh_draw_color_mix_weighted_channel(1U, 0U, 65535U, 65535U), 1U);
}

TEST(draw_color, premultiplied_channels_are_their_share_of_the_alpha)
{
    EXPECT_EQ(lh_draw_color_premultiply(0x336699FFU), 0x336699FFU) << "opaque is left alone";
    EXPECT_EQ(lh_draw_color_premultiply(0x33669900U), 0U) << "transparent has no colour";
    EXPECT_EQ(lh_draw_color_premultiply(0xFF000080U), 0x80000080U);
    for (lh_u32_t alpha = 0U; alpha < 256U; ++alpha)
    {
        for (lh_u32_t value = 0U; value < 256U; ++value)
        {
            const lh_u32_t color =
                lh_draw_color_premultiply((value << 24U) | (value << 16U) | (value << 8U) | alpha);
            const lh_u32_t want = (value * alpha + 127U) / 255U;

            ASSERT_EQ(color, (want << 24U) | (want << 16U) | (want << 8U) | alpha)
                << "value " << value << ", alpha " << alpha;
        }
    }
}
