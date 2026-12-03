#include <lh/ui/nine_slice.h>
#include <lh/ui/scene.h>
#include <lh/test/ui/painter.h>

#include <gtest/gtest.h>

namespace
{
struct draw_call
{
    lh_math_rect_t bounds;
    lh_u16_t image;
};

draw_call draw_calls[LH_UI_NINE_SLICE_PART_COUNT];
lh_u8_t draw_count;

void
draw_image(void *, const lh_math_rect_t *bounds, lh_u16_t image)
{
    if (draw_count >= LH_UI_NINE_SLICE_PART_COUNT)
    {
        return;
    }
    draw_calls[draw_count].bounds = *bounds;
    draw_calls[draw_count].image = image;
    ++draw_count;
}
} // namespace

TEST(lh_ui_nine_slice, paints_nine_resources_in_row_major_rectangles)
{
    lh_ui_painter_ops_t ops = lh_test_ui_painter_get_noop_ops();
    lh_math_rect_t bounds, viewport;
    lh_ui_nine_slice_t frame;
    lh_ui_scene_t scene;
    lh_ui_painter_t painter;
    lh_u16_t images[LH_UI_NINE_SLICE_PART_COUNT];
    lh_math_rect_t expected[LH_UI_NINE_SLICE_PART_COUNT];

    for (lh_u8_t i = 0; i < LH_UI_NINE_SLICE_PART_COUNT; ++i)
    {
        images[i] = (lh_u16_t)(10 + i);
    }
    lh_math_rect_init(&bounds, 10, 20, 100, 80);
    lh_math_rect_init(&viewport, 0, 0, 256, 240);
    lh_ui_nine_slice_init(&frame, &bounds, images, 4, 6, 8, 10);
    lh_ui_scene_init(&scene, lh_ui_nine_slice_get_object_mut(&frame));
    lh_ui_painter_ops_set_draw_image(&ops, draw_image);
    lh_ui_painter_init(&painter, &ops, nullptr);
    lh_math_rect_init(&expected[0], 10, 20, 10, 4);
    lh_math_rect_init(&expected[1], 20, 20, 84, 4);
    lh_math_rect_init(&expected[2], 104, 20, 6, 4);
    lh_math_rect_init(&expected[3], 10, 24, 10, 68);
    lh_math_rect_init(&expected[4], 20, 24, 84, 68);
    lh_math_rect_init(&expected[5], 104, 24, 6, 68);
    lh_math_rect_init(&expected[6], 10, 92, 10, 8);
    lh_math_rect_init(&expected[7], 20, 92, 84, 8);
    lh_math_rect_init(&expected[8], 104, 92, 6, 8);

    draw_count = 0;
    lh_ui_scene_paint(&scene, &painter, &viewport);
    ASSERT_EQ(draw_count, LH_UI_NINE_SLICE_PART_COUNT);
    for (lh_u8_t i = 0; i < LH_UI_NINE_SLICE_PART_COUNT; ++i)
    {
        EXPECT_EQ(draw_calls[i].image, images[i]);
        EXPECT_EQ(lh_math_rect_get_x(&draw_calls[i].bounds), lh_math_rect_get_x(&expected[i]));
        EXPECT_EQ(lh_math_rect_get_y(&draw_calls[i].bounds), lh_math_rect_get_y(&expected[i]));
        EXPECT_EQ(lh_math_rect_get_width(&draw_calls[i].bounds), lh_math_rect_get_width(&expected[i]));
        EXPECT_EQ(lh_math_rect_get_height(&draw_calls[i].bounds),
                  lh_math_rect_get_height(&expected[i]));
    }
}

TEST(lh_ui_nine_slice, clamps_insets_for_small_bounds_and_skips_empty_slots)
{
    lh_ui_painter_ops_t ops = lh_test_ui_painter_get_noop_ops();
    lh_math_rect_t bounds;
    lh_ui_nine_slice_t frame;
    lh_ui_painter_t painter;
    lh_u16_t images[LH_UI_NINE_SLICE_PART_COUNT];

    for (lh_u8_t i = 0; i < LH_UI_NINE_SLICE_PART_COUNT; ++i)
    {
        images[i] = (lh_u16_t)(20 + i);
    }
    lh_math_rect_init(&bounds, 0, 0, 7, 5);
    lh_ui_nine_slice_init(&frame, &bounds, images, 4, 6, 4, 6);
    lh_ui_nine_slice_set_image(&frame, LH_UI_NINE_SLICE_TOP, LH_UI_NINE_SLICE_NO_IMAGE);
    lh_ui_painter_ops_set_draw_image(&ops, draw_image);
    lh_ui_painter_init(&painter, &ops, nullptr);

    draw_count = 0;
    lh_ui_nine_slice_paint(lh_ui_nine_slice_get_object_mut(&frame), &painter, &bounds,
                           lh_bool_false);
    ASSERT_EQ(draw_count, 4);
    EXPECT_EQ(draw_calls[0].image, images[LH_UI_NINE_SLICE_TOP_LEFT]);
    EXPECT_EQ(lh_math_rect_get_width(&draw_calls[0].bounds), 6);
    EXPECT_EQ(lh_math_rect_get_height(&draw_calls[0].bounds), 4);
    EXPECT_EQ(draw_calls[1].image, images[LH_UI_NINE_SLICE_TOP_RIGHT]);
    EXPECT_EQ(lh_math_rect_get_width(&draw_calls[1].bounds), 1);
    EXPECT_EQ(lh_math_rect_get_height(&draw_calls[1].bounds), 4);
    EXPECT_EQ(draw_calls[2].image, images[LH_UI_NINE_SLICE_BOTTOM_LEFT]);
    EXPECT_EQ(lh_math_rect_get_width(&draw_calls[2].bounds), 6);
    EXPECT_EQ(lh_math_rect_get_height(&draw_calls[2].bounds), 1);
    EXPECT_EQ(draw_calls[3].image, images[LH_UI_NINE_SLICE_BOTTOM_RIGHT]);
    EXPECT_EQ(lh_math_rect_get_width(&draw_calls[3].bounds), 1);
    EXPECT_EQ(lh_math_rect_get_height(&draw_calls[3].bounds), 1);
}

TEST(lh_ui_nine_slice, changing_a_resource_or_inset_marks_damage_only_when_changed)
{
    lh_math_rect_t bounds, rectangles[2];
    lh_ui_nine_slice_t frame;
    lh_ui_scene_t scene;
    lh_ui_damage_t damage;

    lh_math_rect_init(&bounds, 10, 12, 40, 30);
    lh_ui_nine_slice_init(&frame, &bounds, nullptr, 4, 4, 4, 4);
    lh_ui_scene_init(&scene, lh_ui_nine_slice_get_object_mut(&frame));
    lh_ui_damage_init(&damage, rectangles, 2, &bounds);
    lh_ui_scene_set_damage(&scene, &damage);
    lh_ui_damage_clear(&damage);

    lh_ui_nine_slice_set_image(&frame, LH_UI_NINE_SLICE_CENTER, 5);
    EXPECT_EQ(lh_ui_damage_get_size(&damage), 1);
    lh_ui_damage_clear(&damage);
    lh_ui_nine_slice_set_image(&frame, LH_UI_NINE_SLICE_CENTER, 5);
    EXPECT_TRUE(lh_ui_damage_is_empty(&damage));

    lh_ui_nine_slice_set_insets(&frame, 5, 4, 4, 4);
    EXPECT_EQ(lh_ui_damage_get_size(&damage), 1);
    lh_ui_damage_clear(&damage);
    lh_ui_nine_slice_set_insets(&frame, 5, 4, 4, 4);
    EXPECT_TRUE(lh_ui_damage_is_empty(&damage));
}
