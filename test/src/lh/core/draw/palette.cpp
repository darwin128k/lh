/**
 * @file palette.cpp
 * @brief Up to 16 colours a 4-bit pixel names by index.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/palette.h>
#include <lh/expect/death.h>

TEST(draw_color, distance_counts_red_green_blue_not_alpha)
{
    EXPECT_EQ(lh_draw_color_get_distance(0x10203040U, 0x10203099U), 0u);
    EXPECT_EQ(lh_draw_color_get_distance(0x000000FFU, 0x030405FFU), 9u + 16u + 25u);
    EXPECT_EQ(lh_draw_color_get_distance(0x000000FFU, 0xFFFFFFFFU), 3u * 255u * 255u);
}

TEST(draw_palette, holds_at_most_sixteen_colours)
{
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette);
    EXPECT_EQ(lh_draw_palette_get_count(&palette), 0u);

    for (lh_u32_t i = 0; i < LH_DRAW_PALETTE_SIZE; ++i)
    {
        ASSERT_TRUE(lh_draw_palette_try_add(&palette, i));
    }
    EXPECT_FALSE(lh_draw_palette_try_add(&palette, 99U));
    EXPECT_EQ(lh_draw_palette_get_count(&palette), LH_DRAW_PALETTE_SIZE);
    EXPECT_EQ(lh_draw_palette_get_color(&palette, 15U), 15u);
    LH_EXPECT_CHECK_DEATH(lh_draw_palette_add(&palette, 99U));
}

TEST(draw_palette, finds_the_exact_colour_or_the_nearest)
{
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette);
    lh_draw_palette_add(&palette, 0x000000FFU); /* 0 black */
    lh_draw_palette_add(&palette, 0xFFFFFFFFU); /* 1 white */
    lh_draw_palette_add(&palette, 0xFF0000FFU); /* 2 red */
    lh_draw_palette_add(&palette, 0xFF0000FFU); /* 3 red again */

    EXPECT_EQ(lh_draw_palette_find_nearest(&palette, 0xFFFFFFFFU), 1u);
    EXPECT_EQ(lh_draw_palette_find_nearest(&palette, 0xE01010FFU), 2u); /* the first of a tie */
    EXPECT_EQ(lh_draw_palette_find_nearest(&palette, 0x202020FFU), 0u);
    EXPECT_EQ(lh_draw_palette_find_nearest(&palette, 0xD0D0D0FFU), 1u);
}
