#include <gtest/gtest.h>

#include <lh/ui/painter/soft.h>

#include <vector>

namespace
{

/* A font of one glyph, 'A': a 2 by 3 block of full ink, three rows above the
   baseline, advance 3, lines 4 high with the baseline 3 down. */
struct tiny_font
{
    lh_byte_t bits[6] = {255, 255, 255, 255, 255, 255};
    lh_pixel_mask_t glyph{};
    lh_byte_t advances[1] = {3};
    lh_s32_t tops[1] = {-3};
    lh_font_range_t range{};
    lh_font_t font{};
    const lh_font_t *table[1] = {&font};

    tiny_font()
    {
        lh_pixel_mask_init(&glyph, bits, 2, 3, 2, 8);
        lh_font_range_init(&range, 'A', 1U, 0U);
        lh_font_init(&font, &glyph, advances, tops, &range, 4, 3, 3, 1U);
    }
};

constexpr lh_u32_t k_red_rgba = 0xFF0000FFU;
constexpr lh_u32_t k_red_argb = 0xFFFF0000U;

struct canvas
{
    std::vector<lh_u32_t> pixels;
    lh_ui_painter_soft_t soft{};
    lh_ui_painter_t painter{};

    canvas(lh_u16_t width, lh_u16_t height) : pixels(static_cast<size_t>(width) * height, 0U)
    {
        lh_ui_painter_soft_init(&soft, pixels.data(), width, height, width);
        lh_ui_painter_soft_bind(&soft, &painter);
    }

    lh_u32_t
    at(int x, int y) const
    {
        return pixels[static_cast<size_t>(y) * lh_ui_painter_soft_get_stride(&soft) + x];
    }
};

lh_math_rect_t
rect(lh_s16_t x, lh_s16_t y, lh_u16_t width, lh_u16_t height)
{
    lh_math_rect_t out;
    lh_math_rect_init(&out, x, y, width, height);
    return out;
}

} // namespace

TEST(ui_painter_soft, init_clips_to_the_whole_target_with_full_opacity_and_no_resources)
{
    canvas c(8U, 4U);
    const lh_math_rect_t *clip = lh_ui_painter_soft_get_clip(&c.soft);

    EXPECT_EQ(lh_math_rect_get_x(clip), 0);
    EXPECT_EQ(lh_math_rect_get_width(clip), 8U);
    EXPECT_EQ(lh_math_rect_get_height(clip), 4U);
    EXPECT_EQ(lh_ui_painter_soft_get_opacity(&c.soft), 255U);
    EXPECT_EQ(lh_ui_painter_soft_get_font(&c.soft, 0U), nullptr);
    EXPECT_EQ(lh_ui_painter_soft_get_image(&c.soft, 0U), nullptr);
    /* Every slot of the contract is filled. */
    EXPECT_EQ(lh_ui_painter_get_capabilities(&c.painter) & LH_UI_PAINTER_CAPABILITY_TEXT,
              LH_UI_PAINTER_CAPABILITY_TEXT);
}

TEST(ui_painter_soft, fill_rect_lays_the_colour_inside_the_clip_only)
{
    canvas c(4U, 4U);
    lh_math_rect_t clip = rect(1, 1, 2U, 2U);
    lh_math_rect_t all = rect(-5, -5, 20U, 20U);

    lh_ui_painter_set_clip(&c.painter, &clip);
    lh_ui_painter_fill_rect(&c.painter, &all, k_red_rgba);
    EXPECT_EQ(c.at(1, 1), k_red_argb);
    EXPECT_EQ(c.at(2, 2), k_red_argb);
    EXPECT_EQ(c.at(0, 0), 0U);
    EXPECT_EQ(c.at(3, 2), 0U);
}

TEST(ui_painter_soft, a_clip_outside_the_target_draws_nothing)
{
    canvas c(4U, 4U);
    lh_math_rect_t outside = rect(10, 10, 2U, 2U);
    lh_math_rect_t all = rect(0, 0, 4U, 4U);

    lh_ui_painter_set_clip(&c.painter, &outside);
    lh_ui_painter_fill_rect(&c.painter, &all, k_red_rgba);
    for (int y = 0; y < 4; ++y)
    {
        for (int x = 0; x < 4; ++x)
        {
            EXPECT_EQ(c.at(x, y), 0U);
        }
    }
}

TEST(ui_painter_soft, opacity_scales_the_alpha_and_zero_draws_nothing)
{
    canvas c(2U, 1U);
    lh_math_rect_t all = rect(0, 0, 2U, 1U);

    c.pixels[0] = 0xFF000000U;
    c.pixels[1] = 0xFF000000U;
    lh_ui_painter_set_opacity(&c.painter, 0U);
    lh_ui_painter_fill_rect(&c.painter, &all, 0xFFFFFFFFU);
    EXPECT_EQ(c.at(0, 0), 0xFF000000U);
    lh_ui_painter_set_opacity(&c.painter, 128U);
    lh_ui_painter_fill_rect(&c.painter, &all, 0xFFFFFFFFU);
    /* White at half over black is mid grey, opaque. */
    EXPECT_EQ(c.at(0, 0), 0xFF808080U);
}

TEST(ui_painter_soft, draw_text_lays_glyphs_on_the_baseline_aligned_in_the_box)
{
    tiny_font f;
    canvas c(8U, 4U);
    lh_math_rect_t box = rect(0, 0, 8U, 4U);

    lh_ui_painter_soft_set_fonts(&c.soft, f.table, 1U);
    lh_ui_painter_draw_text(&c.painter, &box, "A", 1U, 0U, k_red_rgba, LH_UI_TEXT_ALIGN_LEFT);
    /* One line of 4 fills the box: the baseline is row 3, the ink rows 0..2. */
    EXPECT_EQ(c.at(0, 0), k_red_argb);
    EXPECT_EQ(c.at(1, 2), k_red_argb);
    EXPECT_EQ(c.at(2, 0), 0U);
    EXPECT_EQ(c.at(0, 3), 0U);

    canvas r(8U, 4U);
    lh_ui_painter_soft_set_fonts(&r.soft, f.table, 1U);
    lh_ui_painter_draw_text(&r.painter, &box, "A", 1U, 0U, k_red_rgba, LH_UI_TEXT_ALIGN_RIGHT);
    /* Advance 3 in a room of 8: the pen starts at 5. */
    EXPECT_EQ(r.at(5, 0), k_red_argb);
    EXPECT_EQ(r.at(6, 2), k_red_argb);
    EXPECT_EQ(r.at(4, 0), 0U);
}

TEST(ui_painter_soft, draw_text_skips_what_it_cannot_draw)
{
    tiny_font f;
    canvas c(8U, 4U);
    lh_math_rect_t box = rect(0, 0, 8U, 4U);
    const char text[] = {'?', static_cast<char>(0xC0), 'A'};

    lh_ui_painter_soft_set_fonts(&c.soft, f.table, 1U);
    /* No font at index 1: nothing. */
    lh_ui_painter_draw_text(&c.painter, &box, "A", 1U, 1U, k_red_rgba, LH_UI_TEXT_ALIGN_LEFT);
    EXPECT_EQ(c.at(0, 0), 0U);
    /* A code with no glyph and a broken byte move the pen 0: 'A' still starts at 0. */
    lh_ui_painter_draw_text(&c.painter, &box, text, 3U, 0U, k_red_rgba, LH_UI_TEXT_ALIGN_LEFT);
    EXPECT_EQ(c.at(0, 0), k_red_argb);
}

TEST(ui_painter_soft, metrics_come_from_the_font)
{
    tiny_font f;
    canvas c(8U, 4U);
    lh_u16_t ascent = 0U, descent = 0U, gap = 9U, advance = 0U, width = 0U, height = 0U;
    lh_s16_t bearing_x = 9, bearing_y = 0;

    lh_ui_painter_soft_set_fonts(&c.soft, f.table, 1U);
    ASSERT_TRUE(lh_ui_painter_try_get_font_metrics(&c.painter, 0U, &ascent, &descent, &gap));
    EXPECT_EQ(ascent, 3U);
    EXPECT_EQ(descent, 1U);
    EXPECT_EQ(gap, 0U);
    ASSERT_TRUE(lh_ui_painter_try_get_glyph_metrics(&c.painter, 0U, 'A', &advance, &bearing_x,
                                                    &bearing_y, &width, &height));
    EXPECT_EQ(advance, 3U);
    EXPECT_EQ(bearing_x, 0);
    EXPECT_EQ(bearing_y, 3);
    EXPECT_EQ(width, 2U);
    EXPECT_EQ(height, 3U);
    /* No glyph: no ink and no advance, not a failure. */
    ASSERT_TRUE(lh_ui_painter_try_get_glyph_metrics(&c.painter, 0U, 'B', &advance, &bearing_x,
                                                    &bearing_y, &width, &height));
    EXPECT_EQ(advance, 0U);
    EXPECT_EQ(width, 0U);
    EXPECT_FALSE(lh_ui_painter_try_get_font_metrics(&c.painter, 1U, &ascent, &descent, &gap));
}

TEST(ui_painter_soft, measure_text_sums_advances_by_line)
{
    tiny_font f;
    canvas c(8U, 4U);
    lh_u16_t width = 0U, height = 0U;

    lh_ui_painter_soft_set_fonts(&c.soft, f.table, 1U);
    ASSERT_TRUE(lh_ui_painter_try_measure_text(&c.painter, "AA\nA", 4U, 0U, &width, &height));
    EXPECT_EQ(width, 6U);
    EXPECT_EQ(height, 8U);
}

TEST(ui_painter_soft, draw_image_scales_to_the_box_by_the_nearest_pixel)
{
    /* 2 by 1: red, then half-transparent blue. */
    const lh_u32_t source[2] = {0xFF0000FFU, 0x0000FF80U};
    lh_ui_image_t image;
    canvas c(4U, 2U);
    lh_math_rect_t box = rect(0, 0, 4U, 2U);
    lh_u16_t width = 0U, height = 0U;

    lh_ui_image_init(&image, 2U, 1U, source);
    lh_ui_painter_soft_set_images(&c.soft, &image, 1U);
    ASSERT_TRUE(lh_ui_painter_try_get_image_size(&c.painter, 0U, &width, &height));
    EXPECT_EQ(width, 2U);
    EXPECT_EQ(height, 1U);
    lh_ui_painter_draw_image(&c.painter, &box, 0U);
    EXPECT_EQ(c.at(0, 0), k_red_argb);
    EXPECT_EQ(c.at(1, 1), k_red_argb);
    EXPECT_NE(c.at(2, 0), 0U);
    EXPECT_EQ(c.at(2, 0), c.at(3, 1));
    EXPECT_FALSE(lh_ui_painter_try_get_image_size(&c.painter, 1U, &width, &height));
}

/* An opaque image goes straight into the target; the words are the ones the
   general path (each alpha looked at) leaves, clipped and scaled alike, and at a
   lower opacity the image is mixed as before. */
TEST(ui_painter_soft, an_opaque_image_is_the_same_words_as_the_general_path)
{
    lh_u32_t source[3 * 2];

    for (lh_u32_t i = 0U; i < 6U; ++i)
    {
        source[i] = ((i * 2654435761U) & 0xFFFFFF00U) | 0xFFU;
    }
    for (const lh_u8_t opacity : {lh_u8_t{255U}, lh_u8_t{128U}})
    {
        lh_ui_image_t direct;
        lh_ui_image_t general;
        canvas a(9U, 7U);
        canvas b(9U, 7U);
        const lh_math_rect_t box = rect(-1, 1, 8U, 5U);

        lh_ui_image_init(&direct, 3U, 2U, source);
        lh_ui_image_init(&general, 3U, 2U, source);
        lh_ui_image_detect_opaque(&direct);
        ASSERT_TRUE(lh_ui_image_is_opaque(&direct));
        lh_ui_painter_soft_set_images(&a.soft, &direct, 1U);
        lh_ui_painter_soft_set_images(&b.soft, &general, 1U);
        lh_ui_painter_soft_set_opacity(&a.soft, opacity);
        lh_ui_painter_soft_set_opacity(&b.soft, opacity);
        lh_ui_painter_draw_image(&a.painter, &box, 0U);
        lh_ui_painter_draw_image(&b.painter, &box, 0U);
        for (int y = 0; y < 7; ++y)
        {
            for (int x = 0; x < 9; ++x)
            {
                ASSERT_EQ(a.at(x, y), b.at(x, y))
                    << "opacity " << int{opacity} << " at " << x << "," << y;
            }
        }
    }
}

TEST(ui_painter_soft, sample_row_takes_the_nearest_pixel_and_applies_the_opacity)
{
    canvas c(4U, 1U);
    const lh_u32_t source[2] = {0x11223380U, 0x445566FFU};
    lh_u32_t out[4] = {};

    lh_ui_painter_soft_sample_row(&c.soft, source, 0U, 1U << 15, 4U, out);
    EXPECT_EQ(out[0], 0x80112233U);
    EXPECT_EQ(out[1], 0x80112233U);
    EXPECT_EQ(out[2], 0xFF445566U);
    EXPECT_EQ(out[3], 0xFF445566U);

    lh_ui_painter_soft_set_opacity(&c.soft, 128U);
    lh_ui_painter_soft_sample_row(&c.soft, source, 1U << 16, 1U << 16, 1U, out);
    EXPECT_EQ(out[0], 0x80445566U);
}
