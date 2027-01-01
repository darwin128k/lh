#include <lh/core/terminal/input/code.h>
#include <lh/test/cpp.h>

TEST(terminal_input_code, ctrl_and_a_letter_is_text_with_the_control_character)
{
    lh_input_event_t event;

    lh_terminal_input_code_get_event(&event, 0x03, lh_bool_false, 7);
    EXPECT_EQ(lh_input_event_get_kind(&event), lh_input_kind_text);
    EXPECT_EQ(lh_input_event_get_code(&event), 0x03U);
    EXPECT_EQ(lh_input_event_get_mods(&event), LH_INPUT_MODS_CONTROL);
    EXPECT_EQ(lh_input_event_get_time(&event), 7U);
}

TEST(terminal_input_code, with_alt_it_is_no_text)
{
    lh_input_event_t event;

    lh_terminal_input_code_get_event(&event, 'x', lh_bool_true, 0);
    EXPECT_TRUE(lh_input_event_is_key_down(&event, lh_key_other));
    EXPECT_EQ(lh_input_event_get_code(&event), (lh_u32_t)'x');
    EXPECT_EQ(lh_input_event_get_mods(&event), LH_INPUT_MODS_ALT);
    lh_terminal_input_code_get_event(&event, 0x7F, lh_bool_true, 0);
    EXPECT_TRUE(lh_input_event_is_key_down(&event, lh_key_backspace));
    EXPECT_EQ(lh_input_event_get_mods(&event), LH_INPUT_MODS_ALT);
}

TEST(terminal_input_code, both_backspaces_are_one_key)
{
    EXPECT_EQ(lh_terminal_input_code_get_key(0x08), lh_key_backspace);
    EXPECT_EQ(lh_terminal_input_code_get_key(0x7F), lh_key_backspace);
    EXPECT_EQ(lh_terminal_input_code_get_key('\t'), lh_key_tab);
    EXPECT_EQ(lh_terminal_input_code_get_key(' '), lh_key_other);
}
