#include <lh/core/terminal/erase.h>
#include <lh/test/list.h>
#include <lh/test/record.h>

lh_void
terminal_erase_a_line_or_the_window_in_three_parts(lh_test_t *test)
{
    lh_char_t text[128];
    lh_test_record_t sink;

    lh_test_record_init(&sink, text, sizeof(text));
    lh_test_check(test, lh_terminal_erase_line(lh_test_record_get_writer(&sink),
                                               lh_terminal_erase_part_after));
    lh_terminal_erase_line(lh_test_record_get_writer(&sink), lh_terminal_erase_part_before);
    lh_terminal_erase_line(lh_test_record_get_writer(&sink), lh_terminal_erase_part_all);
    lh_test_check_record(test, &sink, "\x1b[0K\x1b[1K\x1b[2K");
    lh_test_check(test, lh_terminal_erase_window(lh_test_record_get_writer(&sink),
                                                 lh_terminal_erase_part_after));
    lh_terminal_erase_window(lh_test_record_get_writer(&sink), lh_terminal_erase_part_before);
    lh_terminal_erase_window(lh_test_record_get_writer(&sink), lh_terminal_erase_part_all);
    lh_test_check_record(test, &sink, "\x1b[0J\x1b[1J\x1b[2J");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(terminal_erase, a_line_or_the_window_in_three_parts),
};

const lh_test_list_t lh_core_terminal_erase_tests = lh_test_list_initializer(entries);
