/**
 * @file box.cpp
 * @brief Tests for `lh/ui/box.h`: the rectangles a border and a padding leave, the
 *        border's four edges, the box painted from a style, and an object's box.
 */

#include <lh/ui/box.h>
#include <lh/ui/painter/soft.h>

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

lh_math_rect_t
rect(int x, int y, int w, int h)
{
    lh_math_rect_t out;
    lh_math_rect_init(&out, static_cast<lh_s16_t>(x), static_cast<lh_s16_t>(y),
                      static_cast<lh_u16_t>(w), static_cast<lh_u16_t>(h));
    return out;
}

void
expect_rect(const lh_math_rect_t &r, int x, int y, int w, int h)
{
    EXPECT_EQ(lh_math_rect_get_x(&r), x);
    EXPECT_EQ(lh_math_rect_get_y(&r), y);
    EXPECT_EQ(lh_math_rect_get_width(&r), w);
    EXPECT_EQ(lh_math_rect_get_height(&r), h);
}

} // namespace

TEST(lh_ui_box, the_inner_rectangle_is_the_box_less_its_border)
{
    const lh_math_rect_t box = rect(10, 20, 30, 8);
    lh_math_rect_t inner;

    lh_ui_box_get_inner(&box, 0U, &inner);
    expect_rect(inner, 10, 20, 30, 8);
    lh_ui_box_get_inner(&box, 2U, &inner);
    expect_rect(inner, 12, 22, 26, 4);
    /* Wider than half the height: nothing left down, the sides still come in. */
    lh_ui_box_get_inner(&box, 5U, &inner);
    expect_rect(inner, 15, 25, 20, 0);
    /* Wider than the box: each edge stops at the box. */
    lh_ui_box_get_inner(&box, 40U, &inner);
    expect_rect(inner, 40, 28, 0, 0);
}

TEST(lh_ui_box, the_insets_are_the_visible_border_and_the_padding)
{
    lh_u16_t top = 0U;
    lh_u16_t right = 0U;
    lh_u16_t bottom = 0U;
    lh_u16_t left = 0U;

    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_padding(&style, 1U, 2U, 3U, 255U);
    EXPECT_EQ(lh_ui_box_get_border_width(&style), 0U);
    lh_ui_style_set_border(&style, 255U, 0x00000001U);
    EXPECT_EQ(lh_ui_box_get_border_width(&style), 255U);
    lh_ui_box_get_insets(&style, &top, &right, &bottom, &left);
    EXPECT_EQ(top, 256U);
    EXPECT_EQ(right, 257U);
    EXPECT_EQ(bottom, 258U);
    EXPECT_EQ(left, 510U);
    lh_ui_style_set_border(&style, 255U, 0xFFFFFF00U);
    EXPECT_EQ(lh_ui_box_get_border_width(&style), 0U);
    lh_ui_box_get_insets(&style, &top, &right, &bottom, &left);
    EXPECT_EQ(top, 1U);
    EXPECT_EQ(left, 255U);
}

TEST(lh_ui_box, the_content_is_the_box_less_the_border_and_the_padding)
{
    const lh_math_rect_t box = rect(10, 20, 30, 8);

    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_padding(&style, 1U, 2U, 3U, 4U);
    lh_math_rect_t content;
    lh_ui_box_get_content(&box, &style, &content);
    expect_rect(content, 14, 21, 24, 4);
    /* Padding wider than the box leaves it empty. */
    lh_ui_style_set_padding(&style, 5U, 20U, 5U, 20U);
    lh_ui_box_get_content(&box, &style, &content);
    expect_rect(content, 30, 25, 0, 0);
    /* A visible border comes off too, as in CSS; one with no alpha takes no room. */
    lh_ui_style_set_padding(&style, 1U, 2U, 3U, 4U);
    lh_ui_style_set_border(&style, 2U, 0xFFFFFFFFU);
    lh_ui_box_get_content(&box, &style, &content);
    expect_rect(content, 16, 23, 20, 0);
    lh_ui_style_set_border(&style, 2U, 0xFFFFFF00U);
    lh_ui_box_get_content(&box, &style, &content);
    expect_rect(content, 14, 21, 24, 4);
    lh_ui_style_set_border(&style, 0U, 0U);
    /* Coordinates are the core's scalar: a corner past 16 bits is where it is. */
    const lh_math_rect_t far = rect(32760, 32760, 100, 100);

    lh_ui_style_set_padding(&style, 10U, 0U, 0U, 10U);
    lh_ui_box_get_content(&far, &style, &content);
    expect_rect(content, 32770, 32770, 90, 90);
}

/* A translucent border is laid once on every pixel of it -- the four edges do not
   overlap -- and nothing inside or outside is touched. */
TEST(lh_ui_box, the_border_lays_each_of_its_pixels_once)
{
    canvas c(12U, 10U);
    const lh_math_rect_t box = rect(1, 1, 10, 8);

    lh_ui_box_paint_border(&c.painter, &box, 2U, 0xFFFFFF80U);
    const lh_u32_t once = c.at(1, 1);

    EXPECT_NE(once, 0xFF000000U);
    for (int y = 0; y < 10; ++y)
    {
        for (int x = 0; x < 12; ++x)
        {
            const bool in_box = x >= 1 && x < 11 && y >= 1 && y < 9;
            const bool inside = x >= 3 && x < 9 && y >= 3 && y < 7;

            EXPECT_EQ(c.at(x, y), in_box && !inside ? once : 0xFF000000U) << x << "," << y;
        }
    }
}

TEST(lh_ui_box, a_border_of_no_width_paints_nothing)
{
    canvas c(4U, 4U);
    const lh_math_rect_t box = rect(0, 0, 4, 4);

    lh_ui_box_paint_border(&c.painter, &box, 0U, 0xFFFFFFFFU);
    for (const lh_u32_t pixel : c.pixels)
    {
        EXPECT_EQ(pixel, 0xFF000000U);
    }
}

/* Without a visible border the background fills the box; under one it fills only
   the inside, so a translucent border is not laid over it; a background of 0 paints
   nothing. */
TEST(lh_ui_box, the_background_fills_the_box_or_the_inside_of_its_border)
{
    const lh_math_rect_t box = rect(0, 0, 6, 6);

    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0x102030FFU);
    {
        canvas c(6U, 6U);

        lh_ui_box_paint(&c.painter, &box, &style, LH_UI_STYLE_STATE_NORMAL, lh_bool_false);
        EXPECT_EQ(c.at(0, 0), 0xFF102030U);
        EXPECT_EQ(c.at(5, 5), 0xFF102030U);
    }
    lh_ui_style_set_border(&style, 1U, 0xA0B0C080U);
    {
        canvas c(6U, 6U);

        lh_ui_box_paint(&c.painter, &box, &style, LH_UI_STYLE_STATE_NORMAL, lh_bool_false);
        EXPECT_EQ(c.at(2, 2), 0xFF102030U);
        /* The border over black, not over the background. */
        canvas border_alone(6U, 6U);

        lh_ui_box_paint_border(&border_alone.painter, &box, 1U, 0xA0B0C080U);
        EXPECT_EQ(c.at(0, 0), border_alone.at(0, 0));
    }
    /* A border colour with no alpha is no border: the background fills the box. */
    lh_ui_style_set_border(&style, 1U, 0xA0B0C000U);
    {
        canvas c(6U, 6U);

        lh_ui_box_paint(&c.painter, &box, &style, LH_UI_STYLE_STATE_NORMAL, lh_bool_false);
        EXPECT_EQ(c.at(0, 0), 0xFF102030U);
    }
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0U);
    {
        canvas c(6U, 6U);

        lh_ui_box_paint(&c.painter, &box, &style, LH_UI_STYLE_STATE_NORMAL, lh_bool_false);
        for (const lh_u32_t pixel : c.pixels)
        {
            EXPECT_EQ(pixel, 0xFF000000U);
        }
    }
}

TEST(lh_ui_box, the_shadow_is_painted_only_when_asked)
{
    const lh_math_rect_t box = rect(0, 0, 4, 4);

    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0U);
    lh_ui_style_set_shadow(&style, 2, 2, 0xFFFFFFFFU);
    canvas without(8U, 8U);
    canvas with(8U, 8U);

    lh_ui_box_paint(&without.painter, &box, &style, LH_UI_STYLE_STATE_NORMAL, lh_bool_false);
    lh_ui_box_paint(&with.painter, &box, &style, LH_UI_STYLE_STATE_NORMAL, lh_bool_true);
    EXPECT_EQ(without.at(5, 5), 0xFF000000U);
    EXPECT_NE(with.at(5, 5), 0xFF000000U);
}

/* An object's box: its own style, state and shadow flag; the content rectangle comes
   back. An object with no style paints nothing and leaves the rectangle alone. */
TEST(lh_ui_box, an_object_paints_its_box_from_its_own_style_and_state)
{
    const lh_math_rect_t box = rect(0, 0, 6, 6);
    lh_math_rect_t content = rect(9, 9, 9, 9);

    lh_ui_object_t object;
    lh_ui_object_init(&object, &box);
    {
        canvas c(6U, 6U);

        EXPECT_FALSE(
            lh_ui_box_try_paint_object(&c.painter, &object, &box, lh_bool_false, &content));
        expect_rect(content, 9, 9, 9, 9);
        EXPECT_EQ(c.at(0, 0), 0xFF000000U);
    }
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0x102030FFU);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_FOCUSED, 0xFFFFFFFFU, 0x405060FFU);
    lh_ui_style_set_padding(&style, 1U, 1U, 1U, 1U);
    lh_ui_object_set_style(&object, &style);
    {
        canvas c(6U, 6U);

        EXPECT_TRUE(lh_ui_box_try_paint_object(&c.painter, &object, &box, lh_bool_true, &content));
        expect_rect(content, 1, 1, 4, 4);
        EXPECT_EQ(c.at(0, 0), 0xFF405060U);
    }
    EXPECT_FALSE(lh_ui_object_is_style_shadow_enabled(&object));
    lh_ui_object_set_style_shadow_enabled(&object, lh_bool_true);
    EXPECT_TRUE(lh_ui_object_is_style_shadow_enabled(&object));
}

/* A container's insets: its style's border and padding, nothing without a style. */
TEST(lh_ui_box, an_object_insets_its_content_by_its_style_or_not_at_all)
{
    const lh_math_rect_t bounds = rect(0, 0, 10, 10);
    lh_u16_t top = 9U;
    lh_u16_t right = 9U;
    lh_u16_t bottom = 9U;
    lh_u16_t left = 9U;

    lh_ui_object_t object;
    lh_ui_object_init(&object, &bounds);
    lh_ui_box_get_object_insets(&object, &top, &right, &bottom, &left);
    EXPECT_EQ(top + right + bottom + left, 0);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_padding(&style, 1U, 2U, 3U, 4U);
    lh_ui_style_set_border(&style, 1U, 0xFFFFFFFFU);
    lh_ui_object_set_style(&object, &style);
    lh_ui_box_get_object_insets(&object, &top, &right, &bottom, &left);
    EXPECT_EQ(top, 2U);
    EXPECT_EQ(right, 3U);
    EXPECT_EQ(bottom, 4U);
    EXPECT_EQ(left, 5U);
}

TEST(lh_ui_box, an_object_content_is_its_box_less_border_and_padding_or_its_bounds)
{
    const lh_math_rect_t bounds = rect(10, 20, 100, 50);
    lh_ui_object_t object;
    lh_ui_object_init(&object, &bounds);
    lh_math_rect_t content;

    lh_ui_box_get_object_content(&object, &bounds, &content);
    EXPECT_TRUE(lh_math_rect_eq(&content, &bounds));
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_border(&style, 2U, 0x000000FFU);
    lh_ui_style_set_padding(&style, 1U, 3U, 5U, 7U);
    lh_ui_object_set_style(&object, &style);
    lh_ui_box_get_object_content(&object, &bounds, &content);
    EXPECT_EQ(lh_math_rect_get_x(&content), 19);
    EXPECT_EQ(lh_math_rect_get_y(&content), 23);
    EXPECT_EQ(lh_math_rect_get_width(&content), 86);
    EXPECT_EQ(lh_math_rect_get_height(&content), 40);
    /* The content may be written over the bounds it is measured from. */
    lh_math_rect_t same = bounds;
    lh_ui_box_get_object_content(&object, &same, &same);
    EXPECT_TRUE(lh_math_rect_eq(&same, &content));
}

/* The paint slot of a container: its box from its style, nothing without one. */
TEST(lh_ui_box, the_paint_slot_paints_the_box_alone)
{
    const lh_math_rect_t bounds = rect(0, 0, 4, 4);
    canvas c(4U, 4U);

    lh_ui_object_t object;
    lh_ui_object_init(&object, &bounds);
    lh_ui_box_paint_object(&object, &c.painter, &bounds, lh_bool_false);
    EXPECT_EQ(c.at(0, 0), 0xFF000000U);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0x102030FFU);
    lh_ui_object_set_style(&object, &style);
    lh_ui_box_paint_object(&object, &c.painter, &bounds, lh_bool_false);
    EXPECT_EQ(c.at(3, 3), 0xFF102030U);
}

/* A wrapper's children fill its content: the bounds less its style's border and
   padding, in its own coordinates; a collapsed child is left alone. */
TEST(lh_ui_box, filling_lays_every_child_over_the_content)
{
    const lh_math_rect_t bounds = rect(30, 40, 20, 10);
    const lh_math_rect_t small = rect(0, 0, 1, 1);
    lh_ui_object_t parent;
    lh_ui_object_init(&parent, &bounds);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &small);
    lh_ui_object_t collapsed;
    lh_ui_object_init(&collapsed, &small);
    lh_ui_object_set_collapsed(&collapsed, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent, &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent, &collapsed));

    lh_ui_box_arrange_fill(&parent);
    expect_rect(*lh_ui_object_get_bounds(&first), 0, 0, 20, 10);
    expect_rect(*lh_ui_object_get_bounds(&collapsed), 0, 0, 1, 1);

    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_border(&style, 1U, 0xFFFFFFFFU);
    lh_ui_style_set_padding(&style, 1U, 2U, 0U, 3U);
    lh_ui_object_set_style(&parent, &style);
    lh_ui_box_arrange_fill(&parent);
    expect_rect(*lh_ui_object_get_bounds(&first), 4, 2, 13, 7);
}

/* An overlay centres its children at their own sizes inside its content; one larger
   than the content starts at the content's edge. */
TEST(lh_ui_box, centring_keeps_each_child_size_in_the_middle_of_the_content)
{
    const lh_math_rect_t bounds = rect(30, 40, 100, 60);
    const lh_math_rect_t small_bounds = rect(7, 7, 40, 20);
    const lh_math_rect_t wide_bounds = rect(0, 0, 200, 10);
    lh_ui_object_t parent;
    lh_ui_object_init(&parent, &bounds);
    lh_ui_object_t small;
    lh_ui_object_init(&small, &small_bounds);
    lh_ui_object_t wide;
    lh_ui_object_init(&wide, &wide_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent, &small));
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent, &wide));

    lh_ui_box_arrange_center(&parent);
    expect_rect(*lh_ui_object_get_bounds(&small), 30, 20, 40, 20);
    expect_rect(*lh_ui_object_get_bounds(&wide), 0, 25, 200, 10);

    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_padding(&style, 10U, 0U, 0U, 20U);
    lh_ui_object_set_style(&parent, &style);
    lh_ui_box_arrange_center(&parent);
    expect_rect(*lh_ui_object_get_bounds(&small), 40, 25, 40, 20);
}
