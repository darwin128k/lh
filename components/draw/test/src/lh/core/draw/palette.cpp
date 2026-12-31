/**
 * @file palette.cpp
 * @brief Colours a pixel names by index.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/palette.h>

namespace
{

/* Black, white, red and red again. */
const lh_u32_t colors[] = {0x000000FFU, 0xFFFFFFFFU, 0xFF0000FFU, 0xFF0000FFU};

} // namespace

TEST(draw_palette, looks_at_the_callers_colours)
{
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, 4U);

    EXPECT_EQ(lh_draw_palette_get_colors(&palette), colors);
    EXPECT_EQ(lh_draw_palette_get_count(&palette), 4u);
    EXPECT_EQ(lh_draw_palette_get_color(&palette, 1U), 0xFFFFFFFFu);

    lh_draw_palette_set_count(&palette, 2U);
    EXPECT_EQ(lh_draw_palette_get_count(&palette), 2u);
}

TEST(draw_palette, finds_a_colour_it_holds_and_only_that)
{
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, 4U);
    lh_usize_t index = 99U;

    EXPECT_TRUE(lh_draw_palette_try_find(&palette, 0xFF0000FFU, &index));
    EXPECT_EQ(index, 2u); /* the first of two */
    EXPECT_TRUE(lh_draw_palette_try_find(&palette, 0x00000000U, &index));
    EXPECT_EQ(index, 0u); /* alpha is not compared */
    index = 99U;
    EXPECT_FALSE(lh_draw_palette_try_find(&palette, 0xFE0000FFU, &index));
    EXPECT_EQ(index, 99u);
}

TEST(draw_palette, finds_the_exact_colour_or_the_nearest)
{
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, 4U);

    EXPECT_EQ(lh_draw_palette_find_nearest(&palette, 0xFFFFFFFFU), 1u);
    EXPECT_EQ(lh_draw_palette_find_nearest(&palette, 0xE01010FFU), 2u); /* the first of a tie */
    EXPECT_EQ(lh_draw_palette_find_nearest(&palette, 0x202020FFU), 0u);
    EXPECT_EQ(lh_draw_palette_find_nearest(&palette, 0xD0D0D0FFU), 1u);
    EXPECT_EQ(lh_draw_palette_find_nearest(&palette, 0xFFFFFF00U), 1u); /* alpha is not compared */
}

TEST(draw_palette, converts_a_colour_to_its_index_unless_it_is_mostly_clear)
{
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, 4U);
    lh_u32_t index = 99U;

    EXPECT_TRUE(lh_draw_palette_try_convert(&palette, 0xF01010FFU, &index));
    EXPECT_EQ(index, 2u);
    EXPECT_TRUE(lh_draw_palette_try_convert(&palette, 0xFFFFFF80U, &index));
    EXPECT_EQ(index, 1u);

    index = 99U;
    EXPECT_FALSE(lh_draw_palette_try_convert(&palette, 0xFFFFFF7FU, &index));
    EXPECT_EQ(index, 99u);
}
