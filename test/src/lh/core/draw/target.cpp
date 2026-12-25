/**
 * @file target.cpp
 * @brief A pixel buffer in memory and the reference rasterizer into it.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/target.h>

#include <vector>

namespace
{

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* A target of w x h pixels, rows padded by 4 bytes, all bytes 0. */
struct buffer
{
    std::vector<lh_byte_t> bytes;
    lh_draw_target_t target{};

    buffer(lh_math_scalar_t w, lh_math_scalar_t h)
        : bytes(static_cast<std::size_t>(h) * (static_cast<std::size_t>(w) * 4U + 4U), 0U)
    {
        lh_draw_target_init(&target, bytes.data(), w, h, static_cast<lh_usize_t>(w) * 4U + 4U);
    }

    lh_u32_t
    at(lh_math_scalar_t x, lh_math_scalar_t y) const
    {
        return lh_draw_target_get_color(&target, x, y);
    }
};

} // namespace

TEST(draw_target, describes_its_buffer)
{
    buffer b(3, 2);
    lh_math_rect_t bounds;
    lh_draw_target_get_bounds(&b.target, &bounds);
    const lh_math_rect_t expected = rect(0, 0, 3, 2);

    EXPECT_TRUE(lh_math_rect_eq(&bounds, &expected));
    EXPECT_EQ(lh_draw_target_get_stride(&b.target), 16u);
    EXPECT_EQ(lh_draw_target_get_offset(&b.target, 2, 1), 16u + 8u);
    EXPECT_EQ(lh_draw_target_get_pixel(&b.target, 2, 1), b.bytes.data() + 24);
}

TEST(draw_target, an_opaque_fill_writes_its_bytes_and_nothing_else)
{
    buffer b(3, 2);
    const lh_math_rect_t box = rect(1, 0, 2, 1);
    lh_draw_target_fill_rect(&b.target, &box, 0x11223344U | 0xFFU);

    EXPECT_EQ(b.bytes,
              (std::vector<lh_byte_t>{0,    0,    0,    0, 0x11, 0x22, 0x33, 0xFF, 0x11,
                                      0x22, 0x33, 0xFF, 0, 0,    0,    0, /* row 0 + padding */
                                      0,    0,    0,    0, 0,    0,    0,    0,    0,
                                      0,    0,    0,    0, 0,    0,    0}));
}

TEST(draw_target, a_fill_is_cut_to_the_bounds)
{
    buffer b(4, 4);
    const lh_math_rect_t spill = rect(-2, 2, 100, 100);
    const lh_math_rect_t outside = rect(10, 10, 5, 5);
    lh_draw_target_fill_rect(&b.target, &spill, 0xFFFFFFFFU);
    lh_draw_target_fill_rect(&b.target, &outside, 0xFF0000FFU);

    for (lh_math_scalar_t y = 0; y < 4; ++y)
    {
        for (lh_math_scalar_t x = 0; x < 4; ++x)
        {
            EXPECT_EQ(b.at(x, y), y >= 2 ? 0xFFFFFFFFU : 0U) << x << ',' << y;
        }
    }
    EXPECT_EQ(b.bytes[16], 0u); /* padding of row 0 untouched */
}

TEST(draw_target, transparent_changes_nothing_and_translucent_blends)
{
    buffer b(2, 1);
    const lh_math_rect_t all = rect(0, 0, 2, 1);
    const lh_math_rect_t right = rect(1, 0, 1, 1);
    lh_draw_target_fill_rect(&b.target, &all, 0xFFFFFFFFU);
    lh_draw_target_fill_rect(&b.target, &all, 0x00FF0000U);
    lh_draw_target_fill_rect(&b.target, &right, 0xFF000080U);

    EXPECT_EQ(b.at(0, 0), 0xFFFFFFFFU);
    EXPECT_EQ(b.at(1, 0), 0xFF7F7FFFU);
}

TEST(draw_target, a_blended_span_of_no_pixels_draws_nothing)
{
    buffer b(3, 2);
    const lh_math_rect_t row = rect(0, 0, 3, 1);
    lh_draw_target_fill_rect(&b.target, &row, 0xFFFFFFFFU);
    const std::vector<lh_byte_t> before = b.bytes;
    lh_draw_target_blend_span(&b.target, 0, 0, 0, 0xFF000080U);
    lh_draw_target_blend_span(&b.target, 0, 0, -1, 0xFF000080U);

    EXPECT_EQ(b.bytes, before);
}

TEST(draw_target, two_translucent_fills_keep_straight_rgba)
{
    buffer b(2, 1);
    const lh_math_rect_t all = rect(0, 0, 2, 1);
    lh_draw_target_fill_rect(&b.target, &all, 0x0000FF80U);
    EXPECT_EQ(b.at(0, 0), 0x0000FF80U);
    lh_draw_target_fill_rect(&b.target, &all, 0xFF000080U);
    EXPECT_EQ(b.at(0, 0), 0xAA0055C0U);
    EXPECT_EQ(b.at(1, 0), 0xAA0055C0U);
}
