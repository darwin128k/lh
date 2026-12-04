/**
 * @file color.cpp
 * @brief One colour of the drawing format and its blend.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/color.h>

#include <vector>

namespace
{

/* The blend spelled out channel by channel with the single-channel brick: what
   ::lh_draw_color_blend_over has to give, whatever it does inside. */
lh_u32_t
reference_blend(lh_u32_t dst, lh_u32_t src)
{
    const lh_u8_t alpha = lh_draw_color_get_alpha(src);
    return lh_draw_color_from_channels(
        lh_draw_color_mix_channel(lh_draw_color_get_red(src), lh_draw_color_get_red(dst), alpha),
        lh_draw_color_mix_channel(lh_draw_color_get_green(src), lh_draw_color_get_green(dst),
                                  alpha),
        lh_draw_color_mix_channel(lh_draw_color_get_blue(src), lh_draw_color_get_blue(dst), alpha),
        lh_draw_color_mix_channel(LH_DRAW_COLOR_OPAQUE, lh_draw_color_get_alpha(dst), alpha));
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
    EXPECT_EQ(lh_draw_color_blend_over(0x00000000U, 0xFF000080U), 0x80000080U);
}

TEST(draw_color, blend_over_mixes_the_four_channels_at_once)
{
    /* Every alpha with every pair of channel values: the same bytes as the
       single-channel mix, four times over. */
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
                    static_cast<lh_u8_t>(target), static_cast<lh_u8_t>(target));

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
