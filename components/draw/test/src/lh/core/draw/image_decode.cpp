/**
 * @file image_decode.cpp
 * @brief Tests for ::lh_draw_image_detect_format, ::lh_draw_image_try_probe_any, and ::lh_draw_image_try_decode_any.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/image/decode.h>

#include <vector>

TEST(draw_image_decode, detects_bmp_png_jpeg_and_unknown)
{
    const lh_byte_t bmp_sig[] = {'B', 'M', 0, 0};
    const lh_byte_t png_sig[] = {0x89U, 0x50U, 0x4EU, 0x47U, 0x0DU, 0x0AU, 0x1AU, 0x0AU};
    const lh_byte_t jpg_sig[] = {0xFFU, 0xD8U, 0xFFU, 0xE0U};
    const lh_byte_t bad_sig[] = {0x00U, 0x01U, 0x02U, 0x03U};

    EXPECT_EQ(lh_draw_image_detect_format(bmp_sig, sizeof(bmp_sig)), lh_draw_image_format_bmp);
    EXPECT_EQ(lh_draw_image_detect_format(png_sig, sizeof(png_sig)), lh_draw_image_format_png);
    EXPECT_EQ(lh_draw_image_detect_format(jpg_sig, sizeof(jpg_sig)), lh_draw_image_format_jpeg);
    EXPECT_EQ(lh_draw_image_detect_format(bad_sig, sizeof(bad_sig)), lh_draw_image_format_unknown);

    lh_draw_image_format_t fmt = lh_draw_image_format_bmp;
    std::vector<lh_byte_t> out(16U, 0U);
    EXPECT_FALSE(lh_draw_image_try_probe_any(bad_sig, sizeof(bad_sig), &fmt, nullptr, nullptr));
    EXPECT_FALSE(lh_draw_image_try_decode_any(bad_sig, sizeof(bad_sig), out.data(), out.size(),
                                              &fmt, nullptr, nullptr));
}

TEST(draw_image_decode, decodes_1x1_bmp_through_unified_entry)
{
    // 1x1 24-bit BGR BMP (green = 0,255,0)
    const lh_byte_t bmp[] = {
        'B', 'M', 58, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0,
        40, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 24, 0,
        0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
        0, 255, 0, 0};

    lh_draw_image_format_t fmt = lh_draw_image_format_unknown;
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    ASSERT_TRUE(lh_draw_image_try_probe_any(bmp, sizeof(bmp), &fmt, &w, &h));
    EXPECT_EQ(fmt, lh_draw_image_format_bmp);
    EXPECT_EQ(w, 1U);
    EXPECT_EQ(h, 1U);

    lh_byte_t rgba[4] = {0};
    ASSERT_TRUE(lh_draw_image_try_decode_any(bmp, sizeof(bmp), rgba, sizeof(rgba), &fmt, &w, &h));
    EXPECT_EQ(rgba[0], 0U);
    EXPECT_EQ(rgba[1], 255U);
    EXPECT_EQ(rgba[2], 0U);
    EXPECT_EQ(rgba[3], 255U);
}
