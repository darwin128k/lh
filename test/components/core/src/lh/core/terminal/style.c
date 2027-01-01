#include <lh/core/terminal/style.h>
#include <lh/test/list.h>
#include <lh/test/record.h>

lh_void
terminal_style_colours_have_a_dark_and_a_bright_row(lh_test_t *test)
{
    lh_char_t text[128];
    lh_test_record_t sink;

    lh_test_record_init(&sink, text, sizeof(text));
    lh_test_check(test, lh_terminal_style_set_foreground(lh_test_record_get_writer(&sink),
                                                         lh_terminal_style_color_black));
    lh_test_check_record(test, &sink, "\x1b[30m");
    lh_terminal_style_set_foreground(lh_test_record_get_writer(&sink),
                                     lh_terminal_style_color_white);
    lh_test_check_record(test, &sink, "\x1b[37m");
    lh_terminal_style_set_foreground(lh_test_record_get_writer(&sink),
                                     lh_terminal_style_color_bright_black);
    lh_test_check_record(test, &sink, "\x1b[90m");
    lh_terminal_style_set_background(lh_test_record_get_writer(&sink), lh_terminal_style_color_red);
    lh_test_check_record(test, &sink, "\x1b[41m");
    lh_terminal_style_set_background(lh_test_record_get_writer(&sink),
                                     lh_terminal_style_color_bright_white);
    lh_test_check_record(test, &sink, "\x1b[107m");
}

lh_void
terminal_style_attributes_add_up_until_the_reset(lh_test_t *test)
{
    lh_char_t text[128];
    lh_test_record_t sink;

    lh_test_record_init(&sink, text, sizeof(text));
    lh_terminal_style_add_attribute(lh_test_record_get_writer(&sink),
                                    lh_terminal_style_attribute_bold);
    lh_terminal_style_add_attribute(lh_test_record_get_writer(&sink),
                                    lh_terminal_style_attribute_reverse);
    lh_terminal_style_reset(lh_test_record_get_writer(&sink));
    lh_test_check_record(test, &sink, "\x1b[1m\x1b[7m\x1b[0m");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(terminal_style, colours_have_a_dark_and_a_bright_row),
    lh_test_entry_of(terminal_style, attributes_add_up_until_the_reset),
};

const lh_test_list_t lh_core_terminal_style_tests = lh_test_list_initializer(entries);
