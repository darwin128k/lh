#include <lh/core/terminal/cursor.h>
#include <lh/test/list.h>
#include <lh/test/record.h>

lh_void
terminal_cursor_moves_in_four_directions(lh_test_t *test)
{
    lh_char_t text[128];
    lh_test_record_t sink;

    lh_test_record_init(&sink, text, sizeof(text));
    lh_test_check(test, lh_terminal_cursor_move(lh_test_record_get_writer(&sink),
                                                lh_terminal_cursor_direction_up, 1));
    lh_terminal_cursor_move(lh_test_record_get_writer(&sink), lh_terminal_cursor_direction_down, 2);
    lh_terminal_cursor_move(lh_test_record_get_writer(&sink), lh_terminal_cursor_direction_right,
                            30);
    lh_terminal_cursor_move(lh_test_record_get_writer(&sink), lh_terminal_cursor_direction_left, 4);
    lh_test_check_record(test, &sink, "\x1b[1A\x1b[2B\x1b[30C\x1b[4D");
}

lh_void
terminal_cursor_no_cells_are_no_move(lh_test_t *test)
{
    lh_char_t text[128];
    lh_test_record_t sink;

    lh_test_record_init(&sink, text, sizeof(text));
    /* A terminal reads 0 as 1, so it must not get it. */
    lh_test_check(test, lh_terminal_cursor_move(lh_test_record_get_writer(&sink),
                                                lh_terminal_cursor_direction_up, 0));
    lh_test_check_eq(test, lh_test_record_get_writes(&sink), 0);
}

lh_void
terminal_cursor_goes_to_a_place_hides_and_comes_back(lh_test_t *test)
{
    lh_char_t text[128];
    lh_test_record_t sink;

    lh_test_record_init(&sink, text, sizeof(text));
    lh_terminal_cursor_set_position(lh_test_record_get_writer(&sink), 3, 12);
    lh_test_check_record(test, &sink, "\x1b[3;12H");
    lh_terminal_cursor_set_column(lh_test_record_get_writer(&sink), 1);
    lh_test_check_record(test, &sink, "\x1b[1G");
    lh_terminal_cursor_set_visible(lh_test_record_get_writer(&sink), lh_bool_false);
    lh_test_check_record(test, &sink, "\x1b[?25l");
    lh_terminal_cursor_set_visible(lh_test_record_get_writer(&sink), lh_bool_true);
    lh_test_check_record(test, &sink, "\x1b[?25h");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(terminal_cursor, moves_in_four_directions),
    lh_test_entry_of(terminal_cursor, no_cells_are_no_move),
    lh_test_entry_of(terminal_cursor, goes_to_a_place_hides_and_comes_back),
};

const lh_test_list_t lh_core_terminal_cursor_tests = lh_test_list_initializer(entries);
