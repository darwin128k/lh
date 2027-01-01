#include <lh/core/terminal/sequence.h>
#include <lh/test/list.h>
#include <lh/test/record.h>

lh_void
terminal_sequence_holds_its_numbers_between_the_bracket_and_the_letter(lh_test_t *test)
{
    lh_char_t text[128];
    lh_test_record_t sink;

    lh_test_record_init(&sink, text, sizeof(text));
    const lh_uint_t params[] = {38, 2, 255, 0, 7};

    lh_test_check(
        test, lh_terminal_sequence_write(lh_test_record_get_writer(&sink), '\0', lh_null, 0, 'H'));
    lh_test_check_record(test, &sink, "\x1b[H");
    lh_test_check(
        test, lh_terminal_sequence_write(lh_test_record_get_writer(&sink), '\0', params, 5, 'm'));
    lh_test_check_record(test, &sink, "\x1b[38;2;255;0;7m");
    lh_test_check(
        test, lh_terminal_sequence_write(lh_test_record_get_writer(&sink), '?', params, 1, 'h'));
    lh_test_check_record(test, &sink, "\x1b[?38h");
}

lh_void
terminal_sequence_is_one_write_even_with_the_longest_numbers(lh_test_t *test)
{
    lh_char_t text[128];
    lh_test_record_t sink;

    lh_test_record_init(&sink, text, sizeof(text));
    const lh_uint_t most = 4294967295U;
    const lh_uint_t params[] = {most, most, most, most, most};

    lh_test_check(
        test, lh_terminal_sequence_write(lh_test_record_get_writer(&sink), '?', params, 5, 'x'));
    lh_test_check_eq(test, lh_test_record_get_writes(&sink), 1);
    lh_test_check_record(test, &sink,
                         "\x1b[?4294967295;4294967295;4294967295;4294967295;4294967295x");
}

lh_void
terminal_sequence_says_when_the_writer_failed(lh_test_t *test)
{
    lh_char_t text[128];
    lh_test_record_t sink;

    lh_test_record_init(&sink, text, sizeof(text));
    lh_test_record_set_broken(&sink, lh_bool_true);
    lh_test_check(
        test, !lh_terminal_sequence_write(lh_test_record_get_writer(&sink), '\0', lh_null, 0, 'H'));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(terminal_sequence, holds_its_numbers_between_the_bracket_and_the_letter),
    lh_test_entry_of(terminal_sequence, is_one_write_even_with_the_longest_numbers),
    lh_test_entry_of(terminal_sequence, says_when_the_writer_failed),
};

const lh_test_list_t lh_core_terminal_sequence_tests = lh_test_list_initializer(entries);
