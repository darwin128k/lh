#include <lh/core/terminal/input/sequence.h>
#include <lh/test/cpp.h>

TEST(terminal_input_sequence, home_and_end_are_known_from_every_terminal)
{
    EXPECT_EQ(lh_terminal_input_sequence_get_key('H', 0), lh_key_home);
    EXPECT_EQ(lh_terminal_input_sequence_get_key('~', 1), lh_key_home);
    EXPECT_EQ(lh_terminal_input_sequence_get_key('~', 7), lh_key_home);
    EXPECT_EQ(lh_terminal_input_sequence_get_key('F', 0), lh_key_end);
    EXPECT_EQ(lh_terminal_input_sequence_get_key('~', 4), lh_key_end);
    EXPECT_EQ(lh_terminal_input_sequence_get_key('~', 8), lh_key_end);
}

TEST(terminal_input_sequence, a_sequence_without_a_key_is_other)
{
    EXPECT_EQ(lh_terminal_input_sequence_get_key('~', 2), lh_key_other);  /* Insert */
    EXPECT_EQ(lh_terminal_input_sequence_get_key('~', 15), lh_key_other); /* F5 */
    EXPECT_EQ(lh_terminal_input_sequence_get_key('~', 0), lh_key_other);
    EXPECT_EQ(lh_terminal_input_sequence_get_key('R', 1), lh_key_other);
}

TEST(terminal_input_sequence, modifiers_are_a_sum_and_one_more)
{
    EXPECT_EQ(lh_terminal_input_sequence_get_mods(0), LH_INPUT_MODS_NONE);
    EXPECT_EQ(lh_terminal_input_sequence_get_mods(1), LH_INPUT_MODS_NONE);
    EXPECT_EQ(lh_terminal_input_sequence_get_mods(2), LH_INPUT_MODS_SHIFT);
    EXPECT_EQ(lh_terminal_input_sequence_get_mods(3), LH_INPUT_MODS_ALT);
    EXPECT_EQ(lh_terminal_input_sequence_get_mods(5), LH_INPUT_MODS_CONTROL);
    EXPECT_EQ(lh_terminal_input_sequence_get_mods(6), LH_INPUT_MODS_CONTROL | LH_INPUT_MODS_SHIFT);
    EXPECT_EQ(lh_terminal_input_sequence_get_mods(9), LH_INPUT_MODS_META);
}
