#include <lh/core/terminal/input.h>
#include <lh/test/list.h>
#include <lh/test/record.h>

/* What was typed at a terminal, in short: a name or a code for every event, with the
   modifiers before it and a space after it. */
struct typed
{
    lh_terminal_input_t input;
    lh_char_t text[256];
    lh_test_record_t record;
};

typedef struct typed typed_t;

lh_void
typed_init(typed_t *self)
{
    lh_terminal_input_init(&self->input);
    lh_test_record_init(&self->record, self->text, sizeof(self->text));
}

lh_void
typed_add(typed_t *self, const lh_input_event_t *event)
{
    static const lh_char_t *const names[] = {
        "other", "tab",  "enter", "escape", "backspace", "delete", "space", "left",    "right",
        "up",    "down", "home",  "end",    "pgup",      "pgdn",   "shift", "control", "alt"};
    const lh_input_mods_t mods = lh_input_event_get_mods(event);
    const lh_key_t key = lh_input_event_get_key(event);
    lh_io_writer_t *writer = lh_test_record_get_writer(&self->record);

    lh_io_writer_print(writer, "%s%s%s", (mods & LH_INPUT_MODS_SHIFT) != 0U ? "S-" : "",
                       (mods & LH_INPUT_MODS_ALT) != 0U ? "A-" : "",
                       (mods & LH_INPUT_MODS_CONTROL) != 0U ? "C-" : "");
    if (lh_input_event_get_kind(event) == lh_input_kind_text || key == lh_key_other)
    {
        lh_io_writer_print(writer, "%u ", (lh_uint_t)lh_input_event_get_code(event));
    }
    else
    {
        lh_io_writer_print(writer, "%s ", names[key]);
    }
}

lh_void
typed_put_byte(typed_t *self, lh_char_t byte)
{
    lh_input_event_t event;

    if (lh_terminal_input_put(&self->input, byte, 0, &event))
    {
        typed_add(self, &event);
    }
}

lh_test_record_t *
typed_put(typed_t *self, const lh_char_t *bytes)
{
    for (; *bytes != '\0'; ++bytes)
    {
        typed_put_byte(self, *bytes);
    }
    return &self->record;
}

lh_test_record_t *
typed_finish(typed_t *self)
{
    lh_input_event_t event;

    if (lh_terminal_input_finish(&self->input, 0, &event))
    {
        typed_add(self, &event);
    }
    return &self->record;
}

lh_void
terminal_input_text_comes_a_character_at_a_time(lh_test_t *test)
{
    typed_t line;

    typed_init(&line);
    lh_test_check_record(test, typed_put(&line, "a \xD0\x9F\xE2\x82\xAC\xF0\x9F\x98\x80"),
                         "97 32 1055 8364 128512 ");
    lh_test_check(test, !lh_terminal_input_is_waiting(&line.input));
}

lh_void
terminal_input_keys_come_whole_from_their_sequences(lh_test_t *test)
{
    typed_t line;

    typed_init(&line);
    lh_test_check_record(test, typed_put(&line, "\x1b[A\x1b[B\x1b[C\x1b[D"), "up down right left ");
    lh_test_check_record(test, typed_put(&line, "\x1bOA\x1bOH\x1bOM"), "up home enter ");
    lh_test_check_record(test, typed_put(&line, "\x1b[3~\x1b[5~\x1b[6~"), "delete pgup pgdn ");
    lh_test_check_record(test, typed_put(&line, "\x1b[1;5C\x1b[3;2~\x1b[Z"),
                         "C-right S-delete S-tab ");
}

lh_void
terminal_input_a_key_cut_anywhere_waits_for_the_rest(lh_test_t *test)
{
    typed_t line;
    const lh_char_t bytes[] = "\x1b[1;5";

    typed_init(&line);
    for (lh_usize_t i = 0; i < sizeof(bytes) - 1U; ++i)
    {
        lh_test_at(test, i);
        typed_put_byte(&line, bytes[i]);
        lh_test_check_eq(test, lh_test_record_get_size(&line.record), 0);
        lh_test_check(test, lh_terminal_input_is_waiting(&line.input));
    }
    lh_test_leave(test);
    lh_test_check_record(test, typed_put(&line, "D"), "C-left ");
    lh_test_check(test, !lh_terminal_input_is_waiting(&line.input));
}

lh_void
terminal_input_the_escape_key_is_told_by_a_pause_or_a_second_escape(lh_test_t *test)
{
    typed_t line;

    typed_init(&line);
    lh_test_check_record(test, typed_finish(&line), "");
    lh_test_check_record(test, typed_put(&line, "\x1b"), "");
    lh_test_check_record(test, typed_finish(&line), "escape ");
    /* The pause ended it. */
    lh_test_check_record(test, typed_put(&line, "[A"), "91 65 ");
    lh_test_check_record(test, typed_put(&line, "\x1b\x1b[A"), "escape up ");
}

lh_void
terminal_input_a_pause_forgets_what_came_in_part(lh_test_t *test)
{
    typed_t line;

    typed_init(&line);
    typed_put(&line, "\x1b[1;");
    lh_test_check_record(test, typed_finish(&line), "");
    lh_test_check_record(test, typed_put(&line, "5"), "53 ");
    typed_put(&line, "\xD0");
    lh_test_check_record(test, typed_finish(&line), "");
    lh_test_check(test, !lh_terminal_input_is_waiting(&line.input));
}

lh_void
terminal_input_alt_is_an_escape_before_the_character(lh_test_t *test)
{
    typed_t line;

    typed_init(&line);
    lh_test_check_record(test,
                         typed_put(&line, "\x1b"
                                          "b\x1b\x7f\x1b\x03"),
                         "A-98 A-backspace A-C-3 ");
    /* Only the one character has it. */
    lh_test_check_record(test, typed_put(&line, "\x1b\xD0\x9Fx"), "A-1055 120 ");
}

lh_void
terminal_input_a_line_end_of_two_bytes_is_one_enter(lh_test_t *test)
{
    typed_t line;

    typed_init(&line);
    lh_test_check_record(test, typed_put(&line, "\r\n"), "enter ");
    lh_test_check_record(test, typed_put(&line, "\n\n\r\r"), "enter enter enter enter ");
    lh_test_check_record(test, typed_put(&line, "x\n"), "120 enter ");
}

lh_void
terminal_input_sequences_that_are_no_key_leave_nothing_behind(lh_test_t *test)
{
    typed_t line;

    typed_init(&line);
    /* Insert, F5, F1 of two terminals, an answer and a mark with its letter. */
    lh_test_check_record(
        test, typed_put(&line, "\x1b[2~\x1b[15~\x1bOP\x1b[[A\x1b[12;40R\x1b[?1;2cz"), "122 ");
    lh_test_check_record(test, typed_put(&line, "\x1b[1;2;3;4;5D"), "S-left ");
    lh_test_check_record(test, typed_put(&line, "\x1b[99999999999999999999~z"), "122 ");
}

lh_void
terminal_input_a_sequence_cut_short_does_not_take_the_next_key(lh_test_t *test)
{
    typed_t line;

    typed_init(&line);
    lh_test_check_record(test, typed_put(&line, "\x1b[1\r"), "enter ");
    lh_test_check_record(test, typed_put(&line, "\x1b[1\x1b[A"), "up ");
    lh_test_check_record(test, typed_put(&line, "\x1b[\xD0\x9F"), "1055 ");
}

lh_void
terminal_input_bytes_that_are_no_text_are_left_out(lh_test_t *test)
{
    typed_t line;

    typed_init(&line);
    lh_test_check_record(test, typed_put(&line, "\x9F\xFF\xC0z"), "122 ");
    /* Cut short by a letter. */
    lh_test_check_record(test, typed_put(&line, "\xD0z"), "122 ");
    /* Cut short by the next one. */
    lh_test_check_record(test, typed_put(&line, "\xD0\xD0\x9F"), "1055 ");
    /* Half of a surrogate pair. */
    lh_test_check_record(test, typed_put(&line, "\xED\xA0\x80z"), "122 ");
    /* A control character above ASCII. */
    lh_test_check_record(test, typed_put(&line, "\xC2\x9Bz"), "122 ");
}

lh_void
terminal_input_any_bytes_at_all_keep_it_inside_its_room(lh_test_t *test)
{
    typed_t line;
    unsigned seed = 1;

    typed_init(&line);
    for (int i = 0; i < 200000; ++i)
    {
        lh_input_event_t event;

        seed = seed * 1103515245U + 12345U;
        /* Mostly the bytes that sequences are made of. */
        const unsigned pick = seed >> 16;
        const char byte =
            (pick & 1U) != 0U ? "\x1b[O;?1~A\xF0\x9F"[(pick >> 1) % 10U] : (char)(pick >> 3);

        lh_terminal_input_put(&line.input, byte, 0, &event);
        lh_test_require_lt(test, lh_terminal_input_get_size(&line.input),
                           LH_TERMINAL_INPUT_BYTES_MAX);
        lh_test_require_le(test, lh_terminal_input_get_param(&line.input),
                           LH_TERMINAL_INPUT_PARAMS_MAX);
    }
    typed_finish(&line);
    lh_test_check_record(test, typed_put(&line, "z"), "122 ");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(terminal_input, text_comes_a_character_at_a_time),
    lh_test_entry_of(terminal_input, keys_come_whole_from_their_sequences),
    lh_test_entry_of(terminal_input, a_key_cut_anywhere_waits_for_the_rest),
    lh_test_entry_of(terminal_input, the_escape_key_is_told_by_a_pause_or_a_second_escape),
    lh_test_entry_of(terminal_input, a_pause_forgets_what_came_in_part),
    lh_test_entry_of(terminal_input, alt_is_an_escape_before_the_character),
    lh_test_entry_of(terminal_input, a_line_end_of_two_bytes_is_one_enter),
    lh_test_entry_of(terminal_input, sequences_that_are_no_key_leave_nothing_behind),
    lh_test_entry_of(terminal_input, a_sequence_cut_short_does_not_take_the_next_key),
    lh_test_entry_of(terminal_input, bytes_that_are_no_text_are_left_out),
    lh_test_entry_of(terminal_input, any_bytes_at_all_keep_it_inside_its_room),
};

const lh_test_list_t lh_core_terminal_input_tests = lh_test_list_initializer(entries);
