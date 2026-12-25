/**
 * @file span.cpp
 * @brief A span of packed pixels in memory, and the blend of one colour over it.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/color.h>
#include <lh/core/draw/span.h>

#include <vector>

namespace
{

/* What the span brick has to give: the single-colour blend, one pixel at a time. */
lh_void
reference_blend(lh_byte_ptr pixels, lh_usize_t count, lh_u32_t color)
{
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_byte_ptr pixel = pixels + i * LH_DRAW_COLOR_PACKED_SIZE;
        lh_draw_color_pack(lh_draw_color_blend_over(lh_draw_color_unpack(pixel), color), pixel);
    }
}

const lh_usize_t guard_bytes = 16U;

/* A run of pixels from a fixed sequence, starting @p offset bytes into a block of
   guard bytes, so that a write past either end of the span shows up as a
   difference. */
struct run
{
    std::vector<lh_byte_t> bytes;
    lh_usize_t count;
    lh_usize_t start;

    run(lh_usize_t pixels, lh_usize_t offset, lh_u32_t seed)
        : bytes(2U * guard_bytes + pixels * LH_DRAW_COLOR_PACKED_SIZE + 16U, 0xA5U), count(pixels),
          start(guard_bytes + offset)
    {
        lh_u32_t state = seed;
        for (lh_usize_t i = 0U; i < count * LH_DRAW_COLOR_PACKED_SIZE; ++i)
        {
            state = state * 1664525U + 1013904223U;
            bytes[start + i] = static_cast<lh_byte_t>(state >> 24);
        }
    }

    lh_byte_ptr
    pixels() const
    {
        return const_cast<lh_byte_ptr>(bytes.data() + start);
    }
};

} // namespace

TEST(draw_span, blends_exactly_what_the_single_colour_blend_gives)
{
    /* Every alpha, every width from 0 to 40 pixels — so that both the vector
       steps and the 0..3 pixels they leave over are covered — and the span
       starting at every offset inside a 16-byte block: the same bytes, byte for
       byte, guards included. */
    lh_u32_t seed = 20261204U;
    for (lh_u32_t alpha = 0U; alpha < 256U; ++alpha)
    {
        for (lh_usize_t count = 0U; count <= 40U; ++count)
        {
            for (lh_usize_t offset = 0U; offset < 16U; ++offset)
            {
                seed = seed * 1664525U + 1013904223U;
                const lh_u32_t color = lh_draw_color_from_channels(
                    static_cast<lh_u8_t>(seed >> 24), static_cast<lh_u8_t>(seed >> 16),
                    static_cast<lh_u8_t>(seed >> 8), static_cast<lh_u8_t>(alpha));
                run expected(count, offset, seed);
                run actual(count, offset, seed);
                reference_blend(expected.pixels(), count, color);
                lh_draw_span_blend(actual.pixels(), count, color);

                ASSERT_EQ(actual.bytes, expected.bytes)
                    << "alpha " << alpha << ", count " << count << ", offset " << offset;
            }
        }
    }
}

TEST(draw_span, every_value_a_lane_can_take_is_the_single_colour_blends)
{
    /* The vector kernel divides a lane by 255 with one multiply-high, where the
       scalar brick shifts and adds. This walks every mix a lane can be asked
       for: all 256 alphas, all 256 values of the source's channels and all 256
       values of a pixel's channels, in spans long enough for whole vector
       steps. */
    const lh_usize_t count = 256U;
    std::vector<lh_byte_t> pristine(count * LH_DRAW_COLOR_PACKED_SIZE);
    std::vector<lh_byte_t> expected(count * LH_DRAW_COLOR_PACKED_SIZE);
    std::vector<lh_byte_t> actual(count * LH_DRAW_COLOR_PACKED_SIZE);

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_draw_color_pack(
            lh_draw_color_from_channels(static_cast<lh_u8_t>(i), static_cast<lh_u8_t>(255U - i),
                                        static_cast<lh_u8_t>((i * 7U) & 0xFFU), 255U),
            pristine.data() + i * LH_DRAW_COLOR_PACKED_SIZE);
    }

    for (lh_u32_t alpha = 0U; alpha < 256U; ++alpha)
    {
        for (lh_u32_t value = 0U; value < 256U; ++value)
        {
            expected = pristine;
            actual = pristine;

            const lh_u32_t color = lh_draw_color_from_channels(
                static_cast<lh_u8_t>(value), static_cast<lh_u8_t>(value),
                static_cast<lh_u8_t>(value), static_cast<lh_u8_t>(alpha));
            reference_blend(expected.data(), count, color);
            lh_draw_span_blend(actual.data(), count, color);
            ASSERT_EQ(actual, expected);
            actual = pristine;
            lh_draw_span_blend_with_opaque_destination(actual.data(), count, color, lh_bool_true);

            ASSERT_EQ(actual, expected) << "alpha " << alpha << ", source " << value;
        }
    }
}

TEST(draw_span, a_whole_row_is_the_same_as_its_pixels_blended_one_by_one)
{
    run expected(480U, 0U, 7U);
    run actual(480U, 0U, 7U);
    reference_blend(expected.pixels(), 480U, 0x00000080U);
    lh_draw_span_blend(actual.pixels(), 480U, 0x00000080U);

    EXPECT_EQ(actual.bytes, expected.bytes);
}

TEST(draw_span, an_opaque_colour_writes_its_own_bytes_and_a_transparent_one_changes_nothing)
{
    lh_byte_t pixels[2U * LH_DRAW_COLOR_PACKED_SIZE] = {0x10, 0x20, 0x30, 0xFF,
                                                        0x40, 0x50, 0x60, 0x00};
    lh_draw_span_blend(pixels, 2U, 0x112233FFU);

    EXPECT_EQ(lh_draw_color_unpack(pixels), 0x112233FFU);
    EXPECT_EQ(lh_draw_color_unpack(pixels + LH_DRAW_COLOR_PACKED_SIZE), 0x112233FFU);

    const std::vector<lh_byte_t> before(pixels, pixels + sizeof(pixels));
    lh_draw_span_blend(pixels, 2U, 0x11223300U);

    EXPECT_EQ(std::vector<lh_byte_t>(pixels, pixels + sizeof(pixels)), before);
}

TEST(draw_span, no_pixels_means_no_bytes_touched)
{
    run actual(0U, 3U, 11U);
    const std::vector<lh_byte_t> before = actual.bytes;
    lh_draw_span_blend(actual.pixels(), 0U, 0x33669980U);

    EXPECT_EQ(actual.bytes, before);
}

TEST(draw_span, opaque_vector_blocks_mixed_blocks_and_scalar_tail_match_on_transparent_layers)
{
    const lh_u32_t colors[] = {0x112233FFU, 0x895623FFU, 0x404040FFU, 0xFE23ABFFU, 0x0000FF80U,
                               0x112233FFU, 0x00000000U, 0x12345601U, 0x10203040U};
    lh_byte_t pixels[sizeof(colors)], expected[sizeof(colors)];
    for (lh_usize_t i = 0U; i < sizeof(colors) / sizeof(colors[0]); ++i)
    {
        lh_draw_color_pack(colors[i], pixels + 4U * i);
        lh_draw_color_pack(colors[i], expected + 4U * i);
    }
    const lh_u32_t src = 0xFF000080U;
    reference_blend(expected, sizeof(colors) / sizeof(colors[0]), src);
    lh_draw_span_blend(pixels, sizeof(colors) / sizeof(colors[0]), src);
    EXPECT_EQ(std::vector<lh_byte_t>(pixels, pixels + sizeof(pixels)),
              std::vector<lh_byte_t>(expected, expected + sizeof(expected)));
    EXPECT_EQ(lh_draw_color_unpack(pixels + 4U * 4U), 0xAA0055C0U);
    EXPECT_EQ(lh_draw_color_unpack(pixels + 4U * 6U), src);
}
