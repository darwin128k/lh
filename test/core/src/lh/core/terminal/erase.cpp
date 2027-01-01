#include "sink.h"

#include <lh/core/terminal/erase.h>
#include <lh/test/cpp.h>

TEST(terminal_erase, a_line_or_the_window_in_three_parts)
{
    terminal_sink sink;

    EXPECT_TRUE(lh_terminal_erase_line(&sink.writer, lh_terminal_erase_part_after));
    lh_terminal_erase_line(&sink.writer, lh_terminal_erase_part_before);
    lh_terminal_erase_line(&sink.writer, lh_terminal_erase_part_all);
    EXPECT_EQ(sink.take(), "\x1b[0K\x1b[1K\x1b[2K");
    EXPECT_TRUE(lh_terminal_erase_window(&sink.writer, lh_terminal_erase_part_after));
    lh_terminal_erase_window(&sink.writer, lh_terminal_erase_part_before);
    lh_terminal_erase_window(&sink.writer, lh_terminal_erase_part_all);
    EXPECT_EQ(sink.take(), "\x1b[0J\x1b[1J\x1b[2J");
}
