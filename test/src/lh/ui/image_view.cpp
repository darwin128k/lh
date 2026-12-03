#include <lh/ui/image_view.h>
#include <lh/ui/scene.h>
#include <lh/test/ui/painter.h>

#include <gtest/gtest.h>

namespace
{
lh_u16_t drawn_image;
lh_math_rect_t drawn_bounds;
lh_math_rect_t filled_bounds;
lh_u32_t filled_color;

void
image(void *, const lh_math_rect_t *bounds, lh_u16_t id)
{
    drawn_image = id;
    lh_math_rect_init(&drawn_bounds, lh_math_rect_get_x(bounds), lh_math_rect_get_y(bounds),
                      lh_math_rect_get_width(bounds), lh_math_rect_get_height(bounds));
}

void
fill(void *, const lh_math_rect_t *bounds, lh_u32_t color)
{
    filled_bounds = *bounds;
    filled_color = color;
}

lh_bool_t
image_size(void *, lh_u16_t id, lh_u16_t *width, lh_u16_t *height)
{
    if (id == 43)
    {
        *width = 65535U;
        *height = 65535U;
        return lh_bool_true;
    }
    if (id != 42)
    {
        return lh_bool_false;
    }
    *width = 12U;
    *height = 9U;
    return lh_bool_true;
}
} // namespace

TEST(lh_ui_image_view, paints_resource_through_generic_scene_painter)
{
    lh_ui_painter_ops_t ops = lh_test_ui_painter_get_noop_ops();
    ops.draw_image = image;
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 5, 6, 12, 9);
    lh_math_rect_t viewport;
    lh_math_rect_init(&viewport, 0, 0, 256, 240);
    lh_ui_image_view_t view;
    lh_ui_image_view_init(&view, &bounds, 42);
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_image_view_get_object_mut(&view));
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, nullptr);

    lh_ui_scene_paint(&scene, &painter, &viewport);

    EXPECT_EQ(drawn_image, 42);
}

TEST(lh_ui_image_view, contain_preserves_aspect_ratio_and_centers_the_image)
{
    lh_ui_painter_ops_t ops = lh_test_ui_painter_get_noop_ops();
    ops.draw_image = image;
    ops.get_image_size = image_size;
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 20, 30, 10, 10);
    lh_math_rect_t viewport;
    lh_math_rect_init(&viewport, 0, 0, 256, 240);
    lh_ui_image_view_t view;
    lh_ui_image_view_init(&view, &bounds, 42);
    lh_ui_image_view_change_fit(&view, LH_UI_IMAGE_FIT_CONTAIN);
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_image_view_get_object_mut(&view));
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, nullptr);

    lh_ui_scene_paint(&scene, &painter, &viewport);

    EXPECT_EQ(lh_ui_image_view_get_fit(&view), LH_UI_IMAGE_FIT_CONTAIN);
    EXPECT_EQ(lh_math_rect_get_x(&drawn_bounds), 20);
    EXPECT_EQ(lh_math_rect_get_y(&drawn_bounds), 31);
    EXPECT_EQ(lh_math_rect_get_width(&drawn_bounds), 10);
    EXPECT_EQ(lh_math_rect_get_height(&drawn_bounds), 7);
}

TEST(lh_ui_image_view, measurement_updates_preferred_size_for_layout)
{
    lh_ui_painter_ops_t ops = lh_test_ui_painter_get_noop_ops();
    ops.get_image_size = image_size;
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 3, 4, 1, 1);
    lh_ui_image_view_t view;
    lh_ui_image_view_init(&view, &bounds, 42);
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, nullptr);

    ASSERT_TRUE(lh_ui_image_view_measure(&view, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_image_view_get_object_mut(&view)), 12);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_image_view_get_object_mut(&view)), 9);

    lh_ui_image_view_change_image(&view, 99);
    EXPECT_FALSE(lh_ui_image_view_measure(&view, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_image_view_get_object_mut(&view)), 12);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_image_view_get_object_mut(&view)), 9);
}

TEST(lh_ui_image_view, contain_bounds_fit_the_content_or_are_the_content_for_an_unknown_image)
{
    lh_ui_painter_ops_t ops = lh_test_ui_painter_get_noop_ops();
    ops.get_image_size = image_size;
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, nullptr);
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 1, 1);
    lh_ui_image_view_t view;
    lh_ui_image_view_init(&view, &bounds, 42);
    lh_math_rect_t content;
    lh_math_rect_init(&content, 100, 50, 24, 40);
    lh_math_rect_t image;

    /* 12 x 9 in 24 x 40: 24 x 18, centred down the height. */
    lh_ui_image_view_get_contain_bounds(&view, &painter, &content, &image);
    EXPECT_EQ(lh_math_rect_get_x(&image), 100);
    EXPECT_EQ(lh_math_rect_get_y(&image), 61);
    EXPECT_EQ(lh_math_rect_get_width(&image), 24);
    EXPECT_EQ(lh_math_rect_get_height(&image), 18);

    lh_ui_image_view_set_image(&view, 99);
    lh_ui_image_view_get_contain_bounds(&view, &painter, &content, &image);
    EXPECT_TRUE(lh_math_rect_eq(&image, &content));
    lh_ui_image_view_set_image(&view, 42);
    lh_math_rect_init(&content, 100, 50, 0, 40);
    lh_ui_image_view_get_contain_bounds(&view, &painter, &content, &image);
    EXPECT_TRUE(lh_math_rect_eq(&image, &content));
}

TEST(lh_ui_image_view, a_styled_view_paints_its_box_and_the_image_inside_border_and_padding)
{
    lh_ui_painter_ops_t ops = lh_test_ui_painter_get_noop_ops();
    ops.draw_image = image;
    ops.fill_rect = fill;
    ops.get_image_size = image_size;
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, nullptr);
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 10, 20, 40, 30);
    lh_ui_image_view_t view;
    lh_ui_image_view_init(&view, &bounds, 42);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0U, 0x203040FFU);
    lh_ui_style_set_padding(&style, 1U, 2U, 3U, 4U);
    lh_ui_object_set_style(lh_ui_image_view_get_object_mut(&view), &style);

    lh_ui_image_view_paint(lh_ui_image_view_get_object_mut(&view), &painter, &bounds,
                           lh_bool_false);
    EXPECT_EQ(filled_color, 0x203040FFU);
    EXPECT_TRUE(lh_math_rect_eq(&filled_bounds, &bounds));
    EXPECT_EQ(lh_math_rect_get_x(&drawn_bounds), 14);
    EXPECT_EQ(lh_math_rect_get_y(&drawn_bounds), 21);
    EXPECT_EQ(lh_math_rect_get_width(&drawn_bounds), 34);
    EXPECT_EQ(lh_math_rect_get_height(&drawn_bounds), 26);

    /* Contained: 12 x 9 in the 34 x 26 content is 34 x 25, centred. */
    lh_ui_image_view_change_fit(&view, LH_UI_IMAGE_FIT_CONTAIN);
    lh_ui_image_view_paint(lh_ui_image_view_get_object_mut(&view), &painter, &bounds,
                           lh_bool_false);
    EXPECT_EQ(lh_math_rect_get_x(&drawn_bounds), 14);
    EXPECT_EQ(lh_math_rect_get_y(&drawn_bounds), 21);
    EXPECT_EQ(lh_math_rect_get_width(&drawn_bounds), 34);
    EXPECT_EQ(lh_math_rect_get_height(&drawn_bounds), 25);
}

TEST(lh_ui_image_view, measurement_counts_the_box_and_fails_past_the_largest_size)
{
    lh_ui_painter_ops_t ops = lh_test_ui_painter_get_noop_ops();
    ops.get_image_size = image_size;
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, nullptr);
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 1, 1);
    lh_ui_image_view_t view;
    lh_ui_image_view_init(&view, &bounds, 42);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_border(&style, 2U, 0xFFFFFFFFU);
    lh_ui_style_set_padding(&style, 1U, 2U, 3U, 4U);
    lh_ui_object_set_style(lh_ui_image_view_get_object_mut(&view), &style);

    ASSERT_TRUE(lh_ui_image_view_measure(&view, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_image_view_get_object_mut(&view)), 22);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_image_view_get_object_mut(&view)), 17);

    /* The largest image with a box around it passes 65535: the size stays. */
    lh_ui_image_view_change_image(&view, 43);
    EXPECT_FALSE(lh_ui_image_view_measure(&view, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_image_view_get_object_mut(&view)), 22);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_image_view_get_object_mut(&view)), 17);
}
