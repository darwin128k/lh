#include <lh/ui/progress.h>

#include <gtest/gtest.h>

#include <vector>

namespace
{
struct fill_entry
{
    lh_math_rect_t bounds;
    lh_u32_t color;
};

void
capture_fill(void *context, const lh_math_rect_t *bounds, lh_u32_t color)
{
    static_cast<std::vector<fill_entry> *>(context)->push_back({*bounds, color});
}
} // namespace

TEST(lh_ui_progress, scales_horizontal_and_bottom_up_vertical_fill)
{
    const lh_ui_painter_ops_t ops{nullptr, capture_fill, nullptr, nullptr, nullptr};
    lh_ui_style_t style;
    std::vector<fill_entry> fills;

    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x101010FFu);
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 10, 20, 100, 20);
    lh_ui_progress_t progress;
    lh_ui_progress_init(&progress, &bounds, &style);
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &fills);
    lh_ui_progress_set_range(&progress, 10, 110);
    EXPECT_EQ(lh_ui_progress_get_value(&progress), 10);
    lh_ui_progress_change_value(&progress, 60);

    lh_ui_progress_paint(lh_ui_progress_get_object_mut(&progress), &painter, &bounds,
                         lh_bool_false);
    ASSERT_EQ(fills.size(), 2u);
    EXPECT_EQ(fills[0].color, 0x101010FFu);
    EXPECT_EQ(lh_math_rect_get_width(&fills[0].bounds), 100);
    EXPECT_EQ(fills[1].color, 0xFFFFFFFFu);
    EXPECT_EQ(lh_math_rect_get_x(&fills[1].bounds), 10);
    EXPECT_EQ(lh_math_rect_get_width(&fills[1].bounds), 50);
    EXPECT_EQ(lh_math_rect_get_height(&fills[1].bounds), 20);

    fills.clear();
    lh_ui_progress_change_vertical(&progress, lh_bool_true);
    lh_ui_progress_change_value(&progress, 35);
    lh_ui_progress_paint(lh_ui_progress_get_object_mut(&progress), &painter, &bounds,
                         lh_bool_false);
    ASSERT_EQ(fills.size(), 2u);
    EXPECT_EQ(lh_math_rect_get_y(&fills[1].bounds), 35);
    EXPECT_EQ(lh_math_rect_get_width(&fills[1].bounds), 100);
    EXPECT_EQ(lh_math_rect_get_height(&fills[1].bounds), 5);
    EXPECT_TRUE(lh_ui_progress_is_vertical(&progress));
}

TEST(lh_ui_progress, clamps_values_and_treats_a_collapsed_range_as_full)
{
    const lh_ui_painter_ops_t ops{nullptr, capture_fill, nullptr, nullptr, nullptr};
    lh_ui_style_t style;
    std::vector<fill_entry> fills;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0);
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 80, 8);
    lh_ui_progress_t progress;
    lh_ui_progress_init(&progress, &bounds, &style);
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &fills);

    lh_ui_progress_change_value(&progress, 200);
    EXPECT_EQ(lh_ui_progress_get_value(&progress), 100);
    lh_ui_progress_set_range(&progress, 80, 40);
    EXPECT_EQ(lh_ui_progress_get_minimum(&progress), 80);
    EXPECT_EQ(lh_ui_progress_get_maximum(&progress), 80);
    EXPECT_EQ(lh_ui_progress_get_value(&progress), 80);
    lh_ui_progress_paint(lh_ui_progress_get_object_mut(&progress), &painter, &bounds,
                         lh_bool_false);
    ASSERT_EQ(fills.size(), 1u);
    EXPECT_EQ(lh_math_rect_get_width(&fills[0].bounds), 80);
}

/* The bar is a box: its background over the whole of it, and the fill inside its
   border and padding. */
TEST(lh_ui_progress, fills_inside_its_border_and_padding)
{
    const lh_ui_painter_ops_t ops{nullptr, capture_fill, nullptr, nullptr, nullptr};
    lh_ui_style_t style;
    std::vector<fill_entry> fills;

    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x202020FFu);
    lh_ui_style_set_padding(&style, 1, 2, 3, 4);
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 10, 20, 106, 14);
    lh_ui_progress_t progress;
    lh_ui_progress_init(&progress, &bounds, &style);
    lh_ui_progress_change_value(&progress, 50);
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &fills);

    lh_ui_progress_paint(lh_ui_progress_get_object_mut(&progress), &painter, &bounds,
                         lh_bool_false);
    ASSERT_EQ(fills.size(), 2u);
    EXPECT_EQ(fills[0].color, 0x202020FFu);
    EXPECT_EQ(lh_math_rect_get_width(&fills[0].bounds), 106);
    /* 100 pixels of content from x 14, y 21, 10 high; half of it filled. */
    EXPECT_EQ(fills[1].color, 0xFFFFFFFFu);
    EXPECT_EQ(lh_math_rect_get_x(&fills[1].bounds), 14);
    EXPECT_EQ(lh_math_rect_get_y(&fills[1].bounds), 21);
    EXPECT_EQ(lh_math_rect_get_width(&fills[1].bounds), 50);
    EXPECT_EQ(lh_math_rect_get_height(&fills[1].bounds), 10);
}
