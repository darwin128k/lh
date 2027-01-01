#include <lh/core/terminal/input.h>
#include <lh/test/cpp.h>

#include <cstring>
#include <string>

namespace
{

/* One event in short: a name or a code, with the modifiers before it. */
std::string
to_text(const lh_input_event_t &event)
{
    static const char *const names[] = {"other", "tab",  "enter", "escape", "backspace", "delete",
                                        "space", "left", "right", "up",     "down",      "home",
                                        "end",   "pgup", "pgdn",  "shift",  "control",   "alt"};
    const lh_input_mods_t mods = lh_input_event_get_mods(&event);
    std::string text;

    text += (mods & LH_INPUT_MODS_SHIFT) != 0U ? "S-" : "";
    text += (mods & LH_INPUT_MODS_ALT) != 0U ? "A-" : "";
    text += (mods & LH_INPUT_MODS_CONTROL) != 0U ? "C-" : "";
    if (lh_input_event_get_kind(&event) == lh_input_kind_text ||
        lh_input_event_get_key(&event) == lh_key_other)
    {
        return text + std::to_string(lh_input_event_get_code(&event)) + " ";
    }
    return text + names[lh_input_event_get_key(&event)] + " ";
}

struct typed
{
    lh_terminal_input_t input;

    typed()
    {
        lh_terminal_input_init(&input);
    }

    /* What these bytes make, each event followed by a space. */
    std::string
    put(const std::string &bytes)
    {
        std::string text;

        for (char byte : bytes)
        {
            lh_input_event_t event;

            if (lh_terminal_input_put(&input, byte, 0, &event))
            {
                text += to_text(event);
            }
        }
        return text;
    }

    std::string
    finish()
    {
        lh_input_event_t event;

        return lh_terminal_input_finish(&input, 0, &event) ? to_text(event) : "";
    }
};

} // namespace

TEST(terminal_input, text_comes_a_character_at_a_time)
{
    typed line;

    EXPECT_EQ(line.put("a \xD0\x9F\xE2\x82\xAC\xF0\x9F\x98\x80"), "97 32 1055 8364 128512 ");
    EXPECT_FALSE(lh_terminal_input_is_waiting(&line.input));
}

TEST(terminal_input, keys_come_whole_from_their_sequences)
{
    typed line;

    EXPECT_EQ(line.put("\x1b[A\x1b[B\x1b[C\x1b[D"), "up down right left ");
    EXPECT_EQ(line.put("\x1bOA\x1bOH\x1bOM"), "up home enter ");
    EXPECT_EQ(line.put("\x1b[3~\x1b[5~\x1b[6~"), "delete pgup pgdn ");
    EXPECT_EQ(line.put("\x1b[1;5C\x1b[3;2~\x1b[Z"), "C-right S-delete S-tab ");
}

TEST(terminal_input, a_key_cut_anywhere_waits_for_the_rest)
{
    typed line;
    const std::string bytes = "\x1b[1;5D";

    for (size_t i = 0; i + 1 < bytes.size(); ++i)
    {
        EXPECT_EQ(line.put(bytes.substr(i, 1)), "");
        EXPECT_TRUE(lh_terminal_input_is_waiting(&line.input)) << "after byte " << i;
    }
    EXPECT_EQ(line.put("D"), "C-left ");
    EXPECT_FALSE(lh_terminal_input_is_waiting(&line.input));
}

TEST(terminal_input, the_escape_key_is_told_by_a_pause_or_a_second_escape)
{
    typed line;

    EXPECT_EQ(line.finish(), "");
    EXPECT_EQ(line.put("\x1b"), "");
    EXPECT_EQ(line.finish(), "escape ");
    EXPECT_EQ(line.put("[A"), "91 65 ") << "the pause ended it";
    EXPECT_EQ(line.put("\x1b\x1b[A"), "escape up ");
}

TEST(terminal_input, a_pause_forgets_what_came_in_part)
{
    typed line;

    line.put("\x1b[1;");
    EXPECT_EQ(line.finish(), "");
    EXPECT_EQ(line.put("5"), "53 ");
    line.put("\xD0");
    EXPECT_EQ(line.finish(), "");
    EXPECT_FALSE(lh_terminal_input_is_waiting(&line.input));
}

TEST(terminal_input, alt_is_an_escape_before_the_character)
{
    typed line;

    EXPECT_EQ(line.put("\x1b"
                       "b\x1b\x7f\x1b\x03"),
              "A-98 A-backspace A-C-3 ");
    EXPECT_EQ(line.put("\x1b\xD0\x9Fx"), "A-1055 120 ") << "only the one character has it";
}

TEST(terminal_input, a_line_end_of_two_bytes_is_one_enter)
{
    typed line;

    EXPECT_EQ(line.put("\r\n"), "enter ");
    EXPECT_EQ(line.put("\n\n\r\r"), "enter enter enter enter ");
    EXPECT_EQ(line.put("x\n"), "120 enter ");
}

TEST(terminal_input, sequences_that_are_no_key_leave_nothing_behind)
{
    typed line;

    /* Insert, F5, F1 of two terminals, an answer and a mark with its letter. */
    EXPECT_EQ(line.put("\x1b[2~\x1b[15~\x1bOP\x1b[[A\x1b[12;40R\x1b[?1;2cz"), "122 ");
    EXPECT_EQ(line.put("\x1b[1;2;3;4;5D"), "S-left ");
    EXPECT_EQ(line.put("\x1b[99999999999999999999~z"), "122 ");
}

TEST(terminal_input, a_sequence_cut_short_does_not_take_the_next_key)
{
    typed line;

    EXPECT_EQ(line.put("\x1b[1\r"), "enter ");
    EXPECT_EQ(line.put("\x1b[1\x1b[A"), "up ");
    EXPECT_EQ(line.put("\x1b[\xD0\x9F"), "1055 ");
}

TEST(terminal_input, bytes_that_are_no_text_are_left_out)
{
    typed line;

    EXPECT_EQ(line.put("\x9F\xFF\xC0z"), "122 ");
    EXPECT_EQ(line.put("\xD0z"), "122 ") << "cut short by a letter";
    EXPECT_EQ(line.put("\xD0\xD0\x9F"), "1055 ") << "cut short by the next one";
    EXPECT_EQ(line.put("\xED\xA0\x80z"), "122 ") << "half of a surrogate pair";
    EXPECT_EQ(line.put("\xC2\x9Bz"), "122 ") << "a control character above ASCII";
}

TEST(terminal_input, any_bytes_at_all_keep_it_inside_its_room)
{
    typed line;
    unsigned seed = 1;

    for (int i = 0; i < 200000; ++i)
    {
        lh_input_event_t event;

        seed = seed * 1103515245U + 12345U;
        /* Mostly the bytes that sequences are made of. */
        const unsigned pick = seed >> 16;
        const char byte = (pick & 1U) != 0U ? "\x1b[O;?1~A\xF0\x9F"[(pick >> 1) % 10U]
                                            : static_cast<char>(pick >> 3);

        lh_terminal_input_put(&line.input, byte, 0, &event);
        ASSERT_LT(lh_terminal_input_get_size(&line.input), LH_TERMINAL_INPUT_BYTES_MAX);
        ASSERT_LE(lh_terminal_input_get_param(&line.input), LH_TERMINAL_INPUT_PARAMS_MAX);
    }
    line.finish();
    EXPECT_EQ(line.put("z"), "122 ");
}
