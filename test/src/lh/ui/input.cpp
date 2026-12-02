extern "C"
{
#include <lh/ui/input.h>
}

#include <gtest/gtest.h>

TEST(lh_ui_input, stores_semantic_actions_without_device_state)
{
    lh_ui_input_t input;
    lh_ui_input_init(&input);
    EXPECT_EQ(lh_ui_input_get_pressed(&input), 0);

    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN | LH_UI_INPUT_ACCEPT);

    EXPECT_TRUE(lh_ui_input_is_pressed(&input, LH_UI_INPUT_DOWN));
    EXPECT_TRUE(lh_ui_input_is_pressed(&input, LH_UI_INPUT_ACCEPT));
    EXPECT_FALSE(lh_ui_input_is_pressed(&input, LH_UI_INPUT_CANCEL));

    lh_ui_input_set_held(&input, LH_UI_INPUT_DOWN);
    EXPECT_EQ(lh_ui_input_get_held(&input), LH_UI_INPUT_DOWN);
}

TEST(lh_ui_input, accepts_only_unicode_scalar_text_events)
{
    lh_ui_input_t input;
    lh_ui_input_init(&input);
    EXPECT_EQ(lh_ui_input_get_text_codepoint(&input), 0u);
    EXPECT_EQ(lh_ui_input_get_text_action(&input), LH_UI_TEXT_ACTION_NONE);

    lh_ui_input_set_text_codepoint(&input, 0x1F642u);
    EXPECT_EQ(lh_ui_input_get_text_codepoint(&input), 0x1F642u);
    lh_ui_input_set_text_codepoint(&input, 0xD800u);
    EXPECT_EQ(lh_ui_input_get_text_codepoint(&input), 0u);
    lh_ui_input_set_text_codepoint(&input, 0x110000u);
    EXPECT_EQ(lh_ui_input_get_text_codepoint(&input), 0u);
    lh_ui_input_set_text_action(&input, LH_UI_TEXT_ACTION_BACKSPACE);
    EXPECT_EQ(lh_ui_input_get_text_action(&input), LH_UI_TEXT_ACTION_BACKSPACE);
    lh_ui_input_set_text_action(&input, 255);
    EXPECT_EQ(lh_ui_input_get_text_action(&input), LH_UI_TEXT_ACTION_NONE);
}
