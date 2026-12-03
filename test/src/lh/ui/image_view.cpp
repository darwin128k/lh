#include <lh/ui/image_view.h>
#include <lh/ui/scene.h>
#include <lh/test/ui/painter.h>

#include <gtest/gtest.h>

namespace
{
lh_u16_t drawn_image;
lh_math_rect_t drawn_bounds;

void
image(void *, const lh_math_rect_t *bounds, lh_u16_t id)
{
    drawn_image = id;
    lh_math_rect_init(&drawn_bounds, lh_math_rect_get_x(bounds), lh_math_rect_get_y(bounds),
                   lh_math_rect_get_width(bounds), lh_math_rect_get_height(bounds));
}

lh_bool_t
image_size(void *, lh_u16_t id, lh_u16_t *width, lh_u16_t *height)
{
    if (id != 42)
    {
        return lh_bool_false;
    }
    *width = 12;
    *height = 9;
    return lh_bool_true;
}
} // namespace

TEST(lh_ui_image_view, paints_resource_through_generic_scene_painter)
{
    lh_ui_painter_ops_t ops = lh_test_ui_painter_get_noop_ops();
    lh_math_rect_t bounds, viewport;
    lh_ui_image_view_t view;
    lh_ui_scene_t scene;
    lh_ui_painter_t painter;
    ops.draw_image = image;
    lh_math_rect_init(&bounds, 5, 6, 12, 9);
    lh_math_rect_init(&viewport, 0, 0, 256, 240);
    lh_ui_image_view_init(&view, &bounds, 42);
    lh_ui_scene_init(&scene, lh_ui_image_view_get_object_mut(&view));
    lh_ui_painter_init(&painter, &ops, nullptr);

    lh_ui_scene_paint(&scene, &painter, &viewport);

    EXPECT_EQ(drawn_image, 42);
}

TEST(lh_ui_image_view, contain_preserves_aspect_ratio_and_centers_the_image)
{
    lh_ui_painter_ops_t ops = lh_test_ui_painter_get_noop_ops();
    lh_math_rect_t bounds, viewport;
    lh_ui_image_view_t view;
    lh_ui_scene_t scene;
    lh_ui_painter_t painter;
    ops.draw_image = image;
    ops.get_image_size = image_size;
    lh_math_rect_init(&bounds, 20, 30, 10, 10);
    lh_math_rect_init(&viewport, 0, 0, 256, 240);
    lh_ui_image_view_init(&view, &bounds, 42);
    lh_ui_image_view_change_fit(&view, LH_UI_IMAGE_FIT_CONTAIN);
    lh_ui_scene_init(&scene, lh_ui_image_view_get_object_mut(&view));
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
    lh_math_rect_t bounds;
    lh_ui_image_view_t view;
    lh_ui_painter_t painter;
    ops.get_image_size = image_size;
    lh_math_rect_init(&bounds, 3, 4, 1, 1);
    lh_ui_image_view_init(&view, &bounds, 42);
    lh_ui_painter_init(&painter, &ops, nullptr);

    ASSERT_TRUE(lh_ui_image_view_measure(&view, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_image_view_get_object_mut(&view)), 12);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_image_view_get_object_mut(&view)), 9);

    lh_ui_image_view_change_image(&view, 99);
    EXPECT_FALSE(lh_ui_image_view_measure(&view, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_image_view_get_object_mut(&view)), 12);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_image_view_get_object_mut(&view)), 9);
}
