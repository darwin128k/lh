/**
 * @file bmp.cpp
 * @brief Tests for ::lh_draw_bmp_try_probe and ::lh_draw_bmp_try_decode.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/bmp.h>

#include <vector>

namespace
{
void
push_le16(std::vector<lh_byte_t> &out, lh_u16_t v)
{
    out.push_back(static_cast<lh_byte_t>(v & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 8U) & 0xFFU));
}

void
push_le32(std::vector<lh_byte_t> &out, lh_u32_t v)
{
    out.push_back(static_cast<lh_byte_t>(v & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 8U) & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 16U) & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 24U) & 0xFFU));
}

std::vector<lh_byte_t>
make_bmp_24_bottom_up_2x2()
{
    std::vector<lh_byte_t> bmp;
    // File header (14 bytes)
    bmp.push_back('B');
    bmp.push_back('M');
    push_le32(bmp, 54U + 16U); // 2 rows * (6 bytes + 2 padding) = 16 bytes
    push_le16(bmp, 0U);
    push_le16(bmp, 0U);
    push_le32(bmp, 54U);

    // DIB header (40 bytes)
    push_le32(bmp, 40U);
    push_le32(bmp, 2U);
    push_le32(bmp, 2U);
    push_le16(bmp, 1U);
    push_le16(bmp, 24U);
    push_le32(bmp, 0U);
    push_le32(bmp, 16U);
    push_le32(bmp, 0U);
    push_le32(bmp, 0U);
    push_le32(bmp, 0U);
    push_le32(bmp, 0U);

    // Bottom row (y=1): blue (0,0,255), white (255,255,255) + 2 pad bytes
    bmp.insert(bmp.end(), {255, 0, 0, 255, 255, 255, 0, 0});
    // Top row (y=0): red (255,0,0), green (0,255,0) + 2 pad bytes
    bmp.insert(bmp.end(), {0, 0, 255, 0, 255, 0, 0, 0});
    return bmp;
}
} // namespace

TEST(draw_bmp, probe_and_decode_24bpp_bottom_up)
{
    const auto bmp = make_bmp_24_bottom_up_2x2();
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    ASSERT_TRUE(lh_draw_bmp_try_probe(bmp.data(), bmp.size(), &w, &h));
    EXPECT_EQ(w, 2U);
    EXPECT_EQ(h, 2U);

    std::vector<lh_byte_t> rgba(16U, 0U);
    ASSERT_TRUE(lh_draw_bmp_try_decode(bmp.data(), bmp.size(), rgba.data(), rgba.size(), &w, &h));
    // y=0: red, green
    EXPECT_EQ(rgba[0], 255U);
    EXPECT_EQ(rgba[1], 0U);
    EXPECT_EQ(rgba[2], 0U);
    EXPECT_EQ(rgba[3], 255U);
    EXPECT_EQ(rgba[4], 0U);
    EXPECT_EQ(rgba[5], 255U);
    EXPECT_EQ(rgba[6], 0U);
    EXPECT_EQ(rgba[7], 255U);
    // y=1: blue, white
    EXPECT_EQ(rgba[8], 0U);
    EXPECT_EQ(rgba[9], 0U);
    EXPECT_EQ(rgba[10], 255U);
    EXPECT_EQ(rgba[11], 255U);
    EXPECT_EQ(rgba[12], 255U);
    EXPECT_EQ(rgba[13], 255U);
    EXPECT_EQ(rgba[14], 255U);
    EXPECT_EQ(rgba[15], 255U);
}

TEST(draw_bmp, rejects_bad_header_or_small_output)
{
    const auto bmp = make_bmp_24_bottom_up_2x2();
    std::vector<lh_byte_t> small(8U, 0U);
    EXPECT_FALSE(lh_draw_bmp_try_decode(bmp.data(), bmp.size(), small.data(), small.size(), nullptr,
                                        nullptr));
    EXPECT_FALSE(lh_draw_bmp_try_probe(bmp.data(), 10U, nullptr, nullptr));
}
