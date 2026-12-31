/**
 * @file image_scale.cpp
 * @brief Tests for `lh/core/draw/image/scale.h`.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/image/scale.h>

#include <vector>

namespace
{
std::vector<lh_byte_t>
pixels_of(const std::vector<lh_u32_t> &colors)
{
    std::vector<lh_byte_t> bytes(colors.size() * LH_DRAW_COLOR_PACKED_SIZE);

    for (std::size_t i = 0U; i < colors.size(); ++i)
    {
        lh_draw_color_pack(colors[i], bytes.data() + i * LH_DRAW_COLOR_PACKED_SIZE);
    }
    return bytes;
}

std::vector<lh_u32_t>
scaled(const std::vector<lh_u32_t> &colors, lh_u32_t width, lh_u32_t height, int out_width,
       int out_height)
{
    const std::vector<lh_byte_t> bytes = pixels_of(colors);
    std::vector<lh_byte_t> out(static_cast<std::size_t>(out_width) * out_height *
                               LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_image_t image;
    lh_draw_target_t target;

    lh_draw_image_init(&image, bytes.data(), width, height, width * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_target_init(&target, out.data(), out_width, out_height,
                        static_cast<lh_usize_t>(out_width) * LH_DRAW_COLOR_PACKED_SIZE);
    EXPECT_TRUE(lh_draw_image_try_scale(&image, &target));
    std::vector<lh_u32_t> result;
    for (std::size_t i = 0U; i < out.size(); i += LH_DRAW_COLOR_PACKED_SIZE)
    {
        result.push_back(lh_draw_color_unpack(out.data() + i));
    }
    return result;
}
} // namespace

TEST(draw_image_scale, the_overlaps_of_a_result_pixel_add_up_to_the_source)
{
    for (lh_u32_t from_size = 1U; from_size < 9U; ++from_size)
    {
        for (lh_u32_t to_size = 1U; to_size < 9U; ++to_size)
        {
            for (lh_u32_t to = 0U; to < to_size; ++to)
            {
                lh_u64_t sum = 0U;

                for (lh_u32_t from = 0U; from < from_size; ++from)
                {
                    sum += lh_draw_image_get_scale_overlap(from, from_size, to, to_size);
                }
                EXPECT_EQ(sum, from_size) << from_size << " to " << to_size << " at " << to;
            }
        }
    }
}

TEST(draw_image_scale, the_same_size_copies_even_the_transparent_pixels)
{
    const std::vector<lh_u32_t> colors = {0x10203040U, 0xAABBCC00U, 0x01020304U, 0xFFFFFFFFU};

    EXPECT_EQ(scaled(colors, 2U, 2U, 2, 2), colors);
}

TEST(draw_image_scale, a_whole_factor_larger_keeps_the_pixels_sharp)
{
    EXPECT_EQ(scaled({0xFF0000FFU, 0x00FF00FFU}, 2U, 1U, 4, 2),
              (std::vector<lh_u32_t>{0xFF0000FFU, 0xFF0000FFU, 0x00FF00FFU, 0x00FF00FFU,
                                     0xFF0000FFU, 0xFF0000FFU, 0x00FF00FFU, 0x00FF00FFU}));
}

TEST(draw_image_scale, a_pixel_on_a_border_is_mixed_from_both_sides)
{
    EXPECT_EQ(scaled({0x000000FFU, 0xFFFFFFFFU}, 2U, 1U, 3, 1),
              (std::vector<lh_u32_t>{0x000000FFU, 0x808080FFU, 0xFFFFFFFFU}));
}

TEST(draw_image_scale, smaller_is_the_average_by_area)
{
    EXPECT_EQ(scaled({0x000000FFU, 0x030303FFU, 0x060606FFU, 0x0F0F0FFFU}, 2U, 2U, 1, 1),
              (std::vector<lh_u32_t>{0x060606FFU}));
    /* Two thirds of the first and one third of the second, and the mirror of it. */
    EXPECT_EQ(scaled({0x000000FFU, 0x030303FFU, 0x000000FFU}, 3U, 1U, 2, 1),
              (std::vector<lh_u32_t>{0x010101FFU, 0x010101FFU}));
}

TEST(draw_image_scale, a_transparent_pixel_lends_no_colour)
{
    EXPECT_EQ(scaled({0xFF000000U, 0x00FF00FFU}, 2U, 1U, 1, 1),
              (std::vector<lh_u32_t>{0x00FF0080U}));
    EXPECT_EQ(scaled({0xFF000000U, 0x00FF0000U}, 2U, 1U, 1, 1), (std::vector<lh_u32_t>{0U}));
}

TEST(draw_image_scale, a_part_is_an_image_with_the_stride_of_the_whole)
{
    const std::vector<lh_byte_t> bytes = pixels_of({1U, 2U, 0x111111FFU, 4U, 5U, 0x333333FFU});
    std::vector<lh_byte_t> out(LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_image_t image;
    lh_draw_target_t target;

    lh_draw_image_init(&image, bytes.data() + 2U * LH_DRAW_COLOR_PACKED_SIZE, 1U, 2U,
                       3U * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_target_init(&target, out.data(), 1, 1, LH_DRAW_COLOR_PACKED_SIZE);
    ASSERT_TRUE(lh_draw_image_try_scale(&image, &target));
    EXPECT_EQ(lh_draw_color_unpack(out.data()), 0x222222FFU);
}

TEST(draw_image_scale, nothing_to_read_or_to_write_is_refused)
{
    lh_byte_t pixel[LH_DRAW_COLOR_PACKED_SIZE] = {1U, 2U, 3U, 4U};
    lh_draw_image_t image;
    lh_draw_target_t target;

    lh_draw_target_init(&target, pixel, 1, 1, sizeof(pixel));
    lh_draw_image_init(&image, pixel, 0U, 1U, 0U);
    EXPECT_FALSE(lh_draw_image_try_scale(&image, &target));
    lh_draw_image_init(&image, nullptr, 1U, 1U, sizeof(pixel));
    EXPECT_FALSE(lh_draw_image_try_scale(&image, &target));
    lh_draw_image_init(&image, pixel, 1U, 1U, sizeof(pixel));
    lh_draw_target_init(&target, pixel, 1, 0, sizeof(pixel));
    EXPECT_FALSE(lh_draw_image_try_scale(&image, &target));
    EXPECT_EQ(pixel[0], 1U);
}
