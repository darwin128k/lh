/**
 * @file png.cpp
 * @brief Tests for ::lh_draw_png_try_probe, ::lh_draw_png_try_unfilter_row,
 *        ::lh_draw_png_try_decode, and ::lh_draw_png_try_encode.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/png.h>
#include <lh/core/hash/crc.h>

#include <algorithm>
#include <memory>
#include <vector>

namespace
{
void
push_be32(std::vector<lh_byte_t> &out, lh_u32_t v)
{
    out.push_back(static_cast<lh_byte_t>((v >> 24U) & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 16U) & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((v >> 8U) & 0xFFU));
    out.push_back(static_cast<lh_byte_t>(v & 0xFFU));
}

void
push_chunk(std::vector<lh_byte_t> &out, const char tag[4], const std::vector<lh_byte_t> &payload)
{
    push_be32(out, static_cast<lh_u32_t>(payload.size()));
    const lh_usize_t tag_pos = out.size();
    out.insert(out.end(), tag, tag + 4);
    out.insert(out.end(), payload.begin(), payload.end());
    const lh_u32_t crc = lh_hash_crc32_update(0U, out.data() + tag_pos, payload.size() + 4U);
    push_be32(out, crc);
}

std::vector<lh_byte_t>
build_test_png_rgba(lh_u32_t w, lh_u32_t h, const std::vector<lh_byte_t> &raw_scanlines)
{
    std::vector<lh_byte_t> png = {0x89U, 0x50U, 0x4EU, 0x47U, 0x0DU, 0x0AU, 0x1AU, 0x0AU};

    std::vector<lh_byte_t> ihdr;
    push_be32(ihdr, w);
    push_be32(ihdr, h);
    ihdr.push_back(8U); // bit depth
    ihdr.push_back(6U); // RGBA
    ihdr.push_back(0U);
    ihdr.push_back(0U);
    ihdr.push_back(0U);
    push_chunk(png, "IHDR", ihdr);

    // zlib header (CMF=0x78, FLG=0x9C -> 0x789C % 31 == 0) + DEFLATE compressed payload
    std::vector<lh_byte_t> zlib_data;
    zlib_data.push_back(0x78U);
    zlib_data.push_back(0x9CU);

    auto encoder = std::make_unique<lh_compress_deflate_encoder_t>();
    std::vector<lh_byte_t> deflated(raw_scanlines.size() * 2U + 64U, 0U);
    lh_usize_t written = 0U;
    EXPECT_TRUE(lh_compress_deflate_try_encode(encoder.get(), raw_scanlines.data(),
                                               raw_scanlines.size(), deflated.data(),
                                               deflated.size(), &written));
    zlib_data.insert(zlib_data.end(), deflated.begin(), deflated.begin() + written);
    // 4-byte trailing adler32 placeholder (deflate_try_decode stops at EOB)
    push_be32(zlib_data, 1U);

    push_chunk(png, "IDAT", zlib_data);
    push_chunk(png, "IEND", {});
    return png;
}
} // namespace

TEST(draw_png, probe_and_decode_rgba_with_filters)
{
    // 2x2 RGBA:
    // row 0 (filter 0 None): (10, 20, 30, 255), (40, 50, 60, 128)
    // row 1 (filter 1 Sub):  delta from left -> (70, 80, 90, 255), (100, 110, 120, 200)
    const std::vector<lh_byte_t> scanlines = {0U, 10U, 20U, 30U, 255U, 40U, 50U, 60U, 128U,
                                              1U, 70U, 80U, 90U, 255U, 30U, 30U, 30U, 201U};
    const auto png = build_test_png_rgba(2U, 2U, scanlines);

    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    ASSERT_TRUE(lh_draw_png_try_probe(png.data(), png.size(), &w, &h));
    EXPECT_EQ(w, 2U);
    EXPECT_EQ(h, 2U);

    std::vector<lh_byte_t> rgba(16U, 0U);
    ASSERT_TRUE(lh_draw_png_try_decode(png.data(), png.size(), rgba.data(), rgba.size(), &w, &h));
    EXPECT_EQ(rgba[0], 10U);
    EXPECT_EQ(rgba[1], 20U);
    EXPECT_EQ(rgba[2], 30U);
    EXPECT_EQ(rgba[3], 255U);
    EXPECT_EQ(rgba[4], 40U);
    EXPECT_EQ(rgba[5], 50U);
    EXPECT_EQ(rgba[6], 60U);
    EXPECT_EQ(rgba[7], 128U);
    EXPECT_EQ(rgba[8], 70U);
    EXPECT_EQ(rgba[9], 80U);
    EXPECT_EQ(rgba[10], 90U);
    EXPECT_EQ(rgba[11], 255U);
    EXPECT_EQ(rgba[12], 100U);
    EXPECT_EQ(rgba[13], 110U);
    EXPECT_EQ(rgba[14], 120U);
    EXPECT_EQ(rgba[15], 200U);
}

TEST(draw_png, rejects_corrupted_crc)
{
    const std::vector<lh_byte_t> scanlines = {0U, 1U, 2U, 3U, 4U};
    auto png = build_test_png_rgba(1U, 1U, scanlines);
    png[15] ^= 0xFFU; // corrupt IHDR
    std::vector<lh_byte_t> rgba(4U, 0U);
    EXPECT_FALSE(
        lh_draw_png_try_decode(png.data(), png.size(), rgba.data(), rgba.size(), nullptr, nullptr));
}

TEST(draw_png, encoded_pixels_decode_to_the_same_bytes)
{
    const lh_u32_t width = 37U;
    const lh_u32_t height = 21U;
    const lh_usize_t stride = width * 4U + 5U;
    std::vector<lh_byte_t> pixels(stride * height);
    for (std::size_t i = 0U; i < pixels.size(); ++i)
    {
        pixels[i] = static_cast<lh_byte_t>(i * i / 7U);
    }
    lh_draw_image_t image;
    lh_draw_image_init(&image, pixels.data(), width, height, stride);
    auto encoder = std::make_unique<lh_compress_deflate_encoder_t>();
    lh_compress_deflate_encoder_init(encoder.get(), LH_COMPRESS_DEFLATE_MATCHER_CHAIN_LIMIT);
    lh_usize_t bound = 0U;
    ASSERT_TRUE(lh_draw_png_try_bound(width, height, &bound));
    std::vector<lh_byte_t> png(bound);
    lh_usize_t size = 0U;
    ASSERT_TRUE(lh_draw_png_try_encode(encoder.get(), &image, png.data(), png.size(), &size));
    ASSERT_LE(size, bound);

    std::vector<lh_byte_t> rgba(width * height * 4U);
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    ASSERT_TRUE(lh_draw_png_try_decode(png.data(), size, rgba.data(), rgba.size(), &w, &h));
    EXPECT_EQ(w, width);
    EXPECT_EQ(h, height);
    for (lh_u32_t y = 0U; y < height; ++y)
    {
        EXPECT_TRUE(std::equal(rgba.begin() + y * width * 4U, rgba.begin() + (y + 1U) * width * 4U,
                               pixels.begin() + static_cast<std::ptrdiff_t>(y * stride)))
            << "row " << y;
    }

    /* A buffer one byte short of what was written is refused at every length. */
    for (lh_usize_t capacity = 0U; capacity < size; ++capacity)
    {
        lh_usize_t untouched = 12345U;

        EXPECT_FALSE(
            lh_draw_png_try_encode(encoder.get(), &image, png.data(), capacity, &untouched));
        EXPECT_EQ(untouched, 12345U);
    }
}

TEST(draw_png, an_empty_image_is_not_encoded)
{
    lh_byte_t pixel[4] = {0U, 0U, 0U, 0U};
    lh_byte_t out[256];
    lh_usize_t size = 0U;
    lh_draw_image_t image;
    auto encoder = std::make_unique<lh_compress_deflate_encoder_t>();

    lh_compress_deflate_encoder_init(encoder.get(), 0U);
    lh_draw_image_init(&image, pixel, 0U, 1U, 0U);
    EXPECT_FALSE(lh_draw_png_try_encode(encoder.get(), &image, out, sizeof(out), &size));
    lh_draw_image_init(&image, nullptr, 1U, 1U, 4U);
    EXPECT_FALSE(lh_draw_png_try_encode(encoder.get(), &image, out, sizeof(out), &size));
}
