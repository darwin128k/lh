#include "sink.h"

#include <lh/core/terminal/sequence.h>
#include <lh/test/cpp.h>

TEST(terminal_sequence, holds_its_numbers_between_the_bracket_and_the_letter)
{
    terminal_sink sink;
    const lh_uint_t params[] = {38, 2, 255, 0, 7};

    EXPECT_TRUE(lh_terminal_sequence_write(&sink.writer, '\0', nullptr, 0, 'H'));
    EXPECT_EQ(sink.take(), "\x1b[H");
    EXPECT_TRUE(lh_terminal_sequence_write(&sink.writer, '\0', params, 5, 'm'));
    EXPECT_EQ(sink.take(), "\x1b[38;2;255;0;7m");
    EXPECT_TRUE(lh_terminal_sequence_write(&sink.writer, '?', params, 1, 'h'));
    EXPECT_EQ(sink.take(), "\x1b[?38h");
}

TEST(terminal_sequence, is_one_write_even_with_the_longest_numbers)
{
    terminal_sink sink;
    const lh_uint_t most = ~0U;
    const lh_uint_t params[] = {most, most, most, most, most};
    const std::string number = std::to_string(most);

    EXPECT_TRUE(lh_terminal_sequence_write(&sink.writer, '?', params, 5, 'x'));
    EXPECT_EQ(sink.writes, 1);
    EXPECT_EQ(sink.take(),
              "\x1b[?" + number + ";" + number + ";" + number + ";" + number + ";" + number + "x");
}

TEST(terminal_sequence, says_when_the_writer_failed)
{
    terminal_sink sink;

    sink.broken = true;
    EXPECT_FALSE(lh_terminal_sequence_write(&sink.writer, '\0', nullptr, 0, 'H'));
}
