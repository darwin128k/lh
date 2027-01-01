#include <lh/core/terminal/input/sequence.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
terminal_input_sequence_home_and_end_are_known_from_every_terminal(lh_test_t *test)
{
    lh_test_check_eq(test, lh_terminal_input_sequence_get_key('H', 0), lh_key_home);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_key('~', 1), lh_key_home);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_key('~', 7), lh_key_home);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_key('F', 0), lh_key_end);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_key('~', 4), lh_key_end);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_key('~', 8), lh_key_end);
}

lh_void
terminal_input_sequence_a_sequence_without_a_key_is_other(lh_test_t *test)
{
    lh_test_check_eq(test, lh_terminal_input_sequence_get_key('~', 2), lh_key_other);  /* Insert */
    lh_test_check_eq(test, lh_terminal_input_sequence_get_key('~', 15), lh_key_other); /* F5 */
    lh_test_check_eq(test, lh_terminal_input_sequence_get_key('~', 0), lh_key_other);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_key('R', 1), lh_key_other);
}

lh_void
terminal_input_sequence_modifiers_are_a_sum_and_one_more(lh_test_t *test)
{
    lh_test_check_eq(test, lh_terminal_input_sequence_get_mods(0), LH_INPUT_MODS_NONE);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_mods(1), LH_INPUT_MODS_NONE);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_mods(2), LH_INPUT_MODS_SHIFT);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_mods(3), LH_INPUT_MODS_ALT);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_mods(5), LH_INPUT_MODS_CONTROL);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_mods(6),
                     LH_INPUT_MODS_CONTROL | LH_INPUT_MODS_SHIFT);
    lh_test_check_eq(test, lh_terminal_input_sequence_get_mods(9), LH_INPUT_MODS_META);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(terminal_input_sequence, home_and_end_are_known_from_every_terminal),
    lh_test_entry_of(terminal_input_sequence, a_sequence_without_a_key_is_other),
    lh_test_entry_of(terminal_input_sequence, modifiers_are_a_sum_and_one_more),
};

const lh_test_list_t lh_core_terminal_input_sequence_tests = lh_test_list_initializer(entries);
