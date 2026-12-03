#include <lh/ui/text/block.h>

#include <gtest/gtest.h>
#include <string>

struct text_block_test_state
{
    const char *lines[4]{};
    lh_u16_t lengths[4]{};
    lh_s16_t ys[4]{};
    lh_u8_t draws = 0;
};

static void
draw_text(void *context, const lh_math_rect_t *bounds, const char *text, lh_u16_t length, lh_u16_t,
          lh_u32_t, lh_u8_t)
{
    auto *state = static_cast<text_block_test_state *>(context);
    if (state->draws < 4)
    {
        state->lines[state->draws] = text;
        state->lengths[state->draws] = length;
        state->ys[state->draws] = lh_math_rect_get_y(bounds);
    }
    ++state->draws;
}

static lh_bool_t
measure_text(void *, const char *, lh_u16_t length, lh_u16_t font, lh_u16_t *width,
             lh_u16_t *height)
{
    if (font != 6)
    {
        return lh_bool_false;
    }
    *width = (lh_u16_t)(length * 5u);
    *height = 8;
    return lh_bool_true;
}

static lh_bool_t
get_font_metrics(void *, lh_u16_t font, lh_u16_t *ascent, lh_u16_t *descent, lh_u16_t *line_gap)
{
    if (font != 6 || ascent == nullptr || descent == nullptr || line_gap == nullptr)
    {
        return lh_bool_false;
    }
    *ascent = 6;
    *descent = 2;
    *line_gap = 0;
    return lh_bool_true;
}

TEST(lh_ui_text_block, wraps_words_and_explicit_breaks_from_the_content_top)
{
    const lh_ui_painter_ops_t ops = {nullptr, nullptr, draw_text, measure_text, nullptr};
    text_block_test_state state{};
    const char text[] = "ONE TWO\nGO";

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 4, 10, 30, 32);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_text(&style, 6, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_text_block_t block;
    lh_ui_text_block_init(&block, &bounds, text, sizeof(text) - 1, &style);
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &state);

    lh_ui_text_block_paint(lh_ui_text_block_get_object_mut(&block), &painter, &bounds,
                           lh_bool_false);

    ASSERT_EQ(state.draws, 3);
    EXPECT_EQ(std::string(state.lines[0], state.lengths[0]), "ONE");
    EXPECT_EQ(std::string(state.lines[1], state.lengths[1]), "TWO");
    EXPECT_EQ(std::string(state.lines[2], state.lengths[2]), "GO");
    EXPECT_EQ(state.ys[0], 10);
    EXPECT_EQ(state.ys[1], 18);
    EXPECT_EQ(state.ys[2], 26);
}

TEST(lh_ui_text_block, measures_height_using_the_current_content_width)
{
    const lh_ui_painter_ops_t ops = {nullptr, nullptr, draw_text,        measure_text, nullptr,
                                     nullptr, nullptr, get_font_metrics, nullptr};
    text_block_test_state state{};

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 20, 8);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_text(&style, 6, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_text_block_t block;
    lh_ui_text_block_init(&block, &bounds, "ONE TWO", 7, &style);
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &state);

    ASSERT_TRUE(lh_ui_text_block_measure(&block, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_text_block_get_object_mut(&block)), 20);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_text_block_get_object_mut(&block)), 16);
    EXPECT_EQ(lh_ui_object_get_baseline(lh_ui_text_block_get_object_mut(&block)), 6);
}

TEST(lh_ui_text_block, empty_text_has_no_content_height)
{
    const lh_ui_painter_ops_t ops = {nullptr, nullptr, draw_text, measure_text, nullptr};
    text_block_test_state state{};

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 20, 8);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_text(&style, 6, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_text_block_t block;
    lh_ui_text_block_init(&block, &bounds, nullptr, 0, &style);
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &state);

    ASSERT_TRUE(lh_ui_text_block_measure(&block, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_width(lh_ui_text_block_get_object_mut(&block)), 20);
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_text_block_get_object_mut(&block)), 0);
}

/* The block is a box: the lines wrap and start inside its border and padding, and
   its measured height and baseline count both, as in CSS. */
TEST(lh_ui_text_block, wraps_and_measures_inside_its_border_and_padding)
{
    const lh_ui_painter_ops_t ops = {nullptr, nullptr, draw_text,        measure_text, nullptr,
                                     nullptr, nullptr, get_font_metrics, nullptr};
    text_block_test_state state{};

    /* 24 wide less a border of 2 on each side: 20, so "ONE TWO" (35) wraps. */
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 4, 10, 24, 40);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_text(&style, 6, LH_UI_TEXT_ALIGN_LEFT);
    lh_ui_style_set_border(&style, 2, 0xFFFFFFFFu);
    lh_ui_style_set_padding(&style, 1, 0, 0, 0);
    lh_ui_text_block_t block;
    lh_ui_text_block_init(&block, &bounds, "ONE TWO", 7, &style);
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &state);

    lh_ui_text_block_paint(lh_ui_text_block_get_object_mut(&block), &painter, &bounds,
                           lh_bool_false);
    ASSERT_EQ(state.draws, 2);
    EXPECT_EQ(state.ys[0], 13);
    EXPECT_EQ(state.ys[1], 21);

    ASSERT_TRUE(lh_ui_text_block_measure(&block, &painter));
    EXPECT_EQ(lh_ui_object_get_preferred_height(lh_ui_text_block_get_object_mut(&block)), 21);
    EXPECT_EQ(lh_ui_object_get_baseline(lh_ui_text_block_get_object_mut(&block)), 9);
}
