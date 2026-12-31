/**
 * @file jpeg.cpp
 * @brief Tests for YCbCr color brick, 8x8 IDCT brick, JPEG Huffman/bits, and baseline JPEG decode.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/color.h>
#include <lh/core/draw/jpeg.h>
#include <lh/core/math/idct8x8.h>

#include <cstring>
#include <vector>

namespace
{
void
push_be16(std::vector<lh_byte_t> &out, lh_u16_t v)
{
    out.push_back(static_cast<lh_byte_t>((v >> 8U) & 0xFFU));
    out.push_back(static_cast<lh_byte_t>(v & 0xFFU));
}

/* Minimal valid 8x8 grayscale baseline JPEG (SOI, DQT, SOF0, DHT DC+AC, SOS, 1 DC=0 + EOB, EOI).
   Quant[0] = 1, DC=0 (symbol 0 -> code 0), AC=EOB (symbol 0 -> code 0). All pixels -> 128. */
std::vector<lh_byte_t>
make_minimal_jpeg_gray_8x8()
{
    std::vector<lh_byte_t> j = {0xFFU, 0xD8U};

    // DQT (marker FF DB, length 67)
    j.push_back(0xFFU);
    j.push_back(0xDBU);
    push_be16(j, 67U);
    j.push_back(0x00U); // 8-bit, table 0
    for (int i = 0; i < 64; ++i)
    {
        j.push_back(1U);
    }

    // SOF0 (marker FF C0, length 11, 8x8, 1 component)
    j.push_back(0xFFU);
    j.push_back(0xC0U);
    push_be16(j, 11U);
    j.push_back(8U);
    push_be16(j, 8U);
    push_be16(j, 8U);
    j.push_back(1U);
    j.push_back(1U);    // component id 1
    j.push_back(0x11U); // 1x1
    j.push_back(0U);    // quant 0

    // DHT DC0: 1 code of length 1 -> symbol 0 (code '0')
    j.push_back(0xFFU);
    j.push_back(0xC4U);
    push_be16(j, 20U);
    j.push_back(0x00U);
    j.push_back(1U);
    for (int i = 1; i < 16; ++i)
    {
        j.push_back(0U);
    }
    j.push_back(0U);

    // DHT AC0: 1 code of length 1 -> symbol 0 (EOB, code '0')
    j.push_back(0xFFU);
    j.push_back(0xC4U);
    push_be16(j, 20U);
    j.push_back(0x10U);
    j.push_back(1U);
    for (int i = 1; i < 16; ++i)
    {
        j.push_back(0U);
    }
    j.push_back(0U);

    // SOS (marker FF DA, length 8)
    j.push_back(0xFFU);
    j.push_back(0xDAU);
    push_be16(j, 8U);
    j.push_back(1U);
    j.push_back(1U);
    j.push_back(0x00U);
    j.push_back(0U);
    j.push_back(63U);
    j.push_back(0U);

    // Entropy data: '0' (DC=0) + '0' (EOB) -> 0x00
    j.push_back(0x00U);
    // EOI
    j.push_back(0xFFU);
    j.push_back(0xD9U);
    return j;
}
} // namespace

TEST(draw_color, ycbcr_to_rgba_brick)
{
    // Black (Y=0, Cb=128, Cr=128) -> (0,0,0,255)
    EXPECT_EQ(lh_draw_color_from_ycbcr(0U, 128U, 128U), 0x000000FFU);
    // White (Y=255, Cb=128, Cr=128) -> (255,255,255,255)
    EXPECT_EQ(lh_draw_color_from_ycbcr(255U, 128U, 128U), 0xFFFFFFFFU);
    // Red-ish (Y=76, Cb=85, Cr=255)
    const lh_u32_t red = lh_draw_color_from_ycbcr(76U, 85U, 255U);
    EXPECT_GE(lh_draw_color_get_red(red), 250U);
    EXPECT_LE(lh_draw_color_get_green(red), 5U);
    EXPECT_LE(lh_draw_color_get_blue(red), 5U);
    EXPECT_EQ(lh_draw_color_get_alpha(red), 255U);
}

TEST(math_idct8x8, dc_only_block_produces_constant_samples)
{
    lh_s32_t coef[64];
    std::memset(coef, 0, sizeof(coef));
    // With all AC=0 and DC=0, output is 128 everywhere after +128 level shift.
    lh_byte_t out[64];
    lh_math_idct8x8(coef, out, 8U);
    for (int i = 0; i < 64; ++i)
    {
        EXPECT_EQ(out[i], 128U);
    }
}

TEST(draw_jpeg, probe_and_decode_minimal_grayscale_8x8)
{
    const auto jpg = make_minimal_jpeg_gray_8x8();
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    ASSERT_TRUE(lh_draw_jpeg_try_probe(jpg.data(), jpg.size(), &w, &h));
    EXPECT_EQ(w, 8U);
    EXPECT_EQ(h, 8U);

    std::vector<lh_byte_t> rgba(8U * 8U * 4U, 0U);
    ASSERT_TRUE(lh_draw_jpeg_try_decode(jpg.data(), jpg.size(), rgba.data(), rgba.size(), &w, &h));
    for (lh_usize_t i = 0U; i < 64U; ++i)
    {
        EXPECT_EQ(rgba[i * 4U + 0U], 128U);
        EXPECT_EQ(rgba[i * 4U + 1U], 128U);
        EXPECT_EQ(rgba[i * 4U + 2U], 128U);
        EXPECT_EQ(rgba[i * 4U + 3U], 255U);
    }
}
