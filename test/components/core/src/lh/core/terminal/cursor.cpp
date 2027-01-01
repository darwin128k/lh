#include "sink.h"

#include <lh/core/terminal/cursor.h>
#include <lh/test/cpp.h>

TEST(terminal_cursor, moves_in_four_directions)
{
    terminal_sink sink;

    EXPECT_TRUE(lh_terminal_cursor_move(&sink.writer, lh_terminal_cursor_direction_up, 1));
    lh_terminal_cursor_move(&sink.writer, lh_terminal_cursor_direction_down, 2);
    lh_terminal_cursor_move(&sink.writer, lh_terminal_cursor_direction_right, 30);
    lh_terminal_cursor_move(&sink.writer, lh_terminal_cursor_direction_left, 4);
    EXPECT_EQ(sink.take(), "\x1b[1A\x1b[2B\x1b[30C\x1b[4D");
}

TEST(terminal_cursor, no_cells_are_no_move)
{
    terminal_sink sink;

    /* A terminal reads 0 as 1, so it must not get it. */
    EXPECT_TRUE(lh_terminal_cursor_move(&sink.writer, lh_terminal_cursor_direction_up, 0));
    EXPECT_EQ(sink.writes, 0);
}

TEST(terminal_cursor, goes_to_a_place_hides_and_comes_back)
{
    terminal_sink sink;

    lh_terminal_cursor_set_position(&sink.writer, 3, 12);
    EXPECT_EQ(sink.take(), "\x1b[3;12H");
    lh_terminal_cursor_set_column(&sink.writer, 1);
    EXPECT_EQ(sink.take(), "\x1b[1G");
    lh_terminal_cursor_set_visible(&sink.writer, lh_bool_false);
    EXPECT_EQ(sink.take(), "\x1b[?25l");
    lh_terminal_cursor_set_visible(&sink.writer, lh_bool_true);
    EXPECT_EQ(sink.take(), "\x1b[?25h");
}
