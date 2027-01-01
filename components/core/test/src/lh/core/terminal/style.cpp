#include "sink.h"

#include <lh/core/terminal/style.h>
#include <lh/test/cpp.h>

TEST(terminal_style, colours_have_a_dark_and_a_bright_row)
{
    terminal_sink sink;

    EXPECT_TRUE(lh_terminal_style_set_foreground(&sink.writer, lh_terminal_style_color_black));
    EXPECT_EQ(sink.take(), "\x1b[30m");
    lh_terminal_style_set_foreground(&sink.writer, lh_terminal_style_color_white);
    EXPECT_EQ(sink.take(), "\x1b[37m");
    lh_terminal_style_set_foreground(&sink.writer, lh_terminal_style_color_bright_black);
    EXPECT_EQ(sink.take(), "\x1b[90m");
    lh_terminal_style_set_background(&sink.writer, lh_terminal_style_color_red);
    EXPECT_EQ(sink.take(), "\x1b[41m");
    lh_terminal_style_set_background(&sink.writer, lh_terminal_style_color_bright_white);
    EXPECT_EQ(sink.take(), "\x1b[107m");
}

TEST(terminal_style, attributes_add_up_until_the_reset)
{
    terminal_sink sink;

    lh_terminal_style_add_attribute(&sink.writer, lh_terminal_style_attribute_bold);
    lh_terminal_style_add_attribute(&sink.writer, lh_terminal_style_attribute_reverse);
    lh_terminal_style_reset(&sink.writer);
    EXPECT_EQ(sink.take(), "\x1b[1m\x1b[7m\x1b[0m");
}
