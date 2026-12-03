/**
 * @file panel.cpp
 * @brief Tests for `lh/ui/panel.h`: a panel is a box, and its palette is a gradient
 *        laid over the background inside the border.
 */

#include <lh/ui/painter/soft.h>
#include <lh/ui/panel.h>

#include <gtest/gtest.h>

#include <vector>

namespace
{

/* A software painter over a small ARGB buffer, cleared to opaque black. */
struct canvas
{
    std::vector<lh_u32_t> pixels;
    lh_ui_painter_soft_t soft{};
    lh_ui_painter_t painter{};
    lh_u16_t width;

    canvas(lh_u16_t w, lh_u16_t h) : pixels(static_cast<size_t>(w) * h, 0xFF000000U), width(w)
    {
        lh_ui_painter_soft_init(&soft, pixels.data(), w, h, w);
        lh_ui_painter_soft_bind(&soft, &painter);
    }

    lh_u32_t
    at(int x, int y) const
    {
        return pixels[static_cast<size_t>(y) * width + static_cast<size_t>(x)];
    }
};

const lh_u32_t k_palette[2] = {0x102030FFU, 0x405060FFU};

} // namespace

TEST(lh_ui_panel, a_panel_with_no_style_lays_its_gradient_over_its_bounds)
{
    canvas c(8U, 8U);
    lh_math_rect_t bounds;

    lh_math_rect_init(&bounds, 0, 0, 8U, 8U);
    lh_ui_panel_t panel;
    lh_ui_panel_init(&panel, &bounds);
    lh_ui_panel_set_background(&panel, k_palette, 2U);
    lh_ui_panel_paint(lh_ui_panel_get_object_mut(&panel), &c.painter, &bounds, lh_bool_false);
    EXPECT_EQ(c.at(0, 0), 0xFF102030U);
    EXPECT_EQ(c.at(7, 7), 0xFF405060U);
}

/* The style's box first: its background where the palette leaves nothing, its border
   along the edges, and the gradient over the background inside the border. */
TEST(lh_ui_panel, the_gradient_lies_inside_the_border_of_its_box)
{
    lh_ui_style_t style;

    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0x777777FFU);
    lh_ui_style_set_border(&style, 1U, 0xA0B0C0FFU);
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 8U, 8U);
    lh_ui_panel_t panel;
    lh_ui_panel_init(&panel, &bounds);
    lh_ui_object_change_style(lh_ui_panel_get_object_mut(&panel), &style);
    {
        canvas c(8U, 8U);

        lh_ui_panel_paint(lh_ui_panel_get_object_mut(&panel), &c.painter, &bounds, lh_bool_false);
        EXPECT_EQ(c.at(0, 0), 0xFFA0B0C0U);
        EXPECT_EQ(c.at(3, 3), 0xFF777777U);
    }
    lh_ui_panel_set_background(&panel, k_palette, 2U);
    lh_math_rect_t face;
    lh_ui_panel_get_face(&panel, &bounds, &face);
    EXPECT_EQ(lh_math_rect_get_x(&face), 1);
    EXPECT_EQ(lh_math_rect_get_width(&face), 6);
    {
        canvas c(8U, 8U);

        lh_ui_panel_paint(lh_ui_panel_get_object_mut(&panel), &c.painter, &bounds, lh_bool_false);
        EXPECT_EQ(c.at(0, 0), 0xFFA0B0C0U);
        EXPECT_EQ(c.at(1, 1), 0xFF102030U);
        EXPECT_EQ(c.at(6, 6), 0xFF405060U);
        EXPECT_EQ(c.at(7, 7), 0xFFA0B0C0U);
    }
}

/* The shadow is the style's, as for every object, and the panel casts it. */
TEST(lh_ui_panel, casts_the_shadow_of_its_style)
{
    canvas c(10U, 10U);
    lh_ui_style_t style;

    lh_ui_style_init(&style);
    lh_ui_style_set_shadow(&style, 2, 2, 0xFFFFFFFFU);
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 6U, 6U);
    lh_ui_panel_t panel;
    lh_ui_panel_init(&panel, &bounds);
    lh_ui_object_change_style(lh_ui_panel_get_object_mut(&panel), &style);
    EXPECT_TRUE(lh_ui_object_is_style_shadow_enabled(lh_ui_panel_get_object_mut(&panel)));
    lh_ui_panel_paint(lh_ui_panel_get_object_mut(&panel), &c.painter, &bounds, lh_bool_false);
    EXPECT_EQ(c.at(7, 7), 0xFFFFFFFFU);
    EXPECT_EQ(c.at(9, 9), 0xFF000000U);
}
