#include <lh/core/terminal/input/code.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
terminal_input_code_ctrl_and_a_letter_is_text_with_the_control_character(lh_test_t *test)
{
    lh_input_event_t event;

    lh_terminal_input_code_get_event(&event, 0x03, lh_bool_false, 7);
    lh_test_check_eq(test, lh_input_event_get_kind(&event), lh_input_kind_text);
    lh_test_check_eq(test, lh_input_event_get_code(&event), 0x03U);
    lh_test_check_eq(test, lh_input_event_get_mods(&event), LH_INPUT_MODS_CONTROL);
    lh_test_check_eq(test, lh_input_event_get_time(&event), 7U);
}

lh_void
terminal_input_code_with_alt_it_is_no_text(lh_test_t *test)
{
    lh_input_event_t event;

    lh_terminal_input_code_get_event(&event, 'x', lh_bool_true, 0);
    lh_test_check(test, lh_input_event_is_key_down(&event, lh_key_other));
    lh_test_check_eq(test, lh_input_event_get_code(&event), (lh_u32_t)'x');
    lh_test_check_eq(test, lh_input_event_get_mods(&event), LH_INPUT_MODS_ALT);
    lh_terminal_input_code_get_event(&event, 0x7F, lh_bool_true, 0);
    lh_test_check(test, lh_input_event_is_key_down(&event, lh_key_backspace));
    lh_test_check_eq(test, lh_input_event_get_mods(&event), LH_INPUT_MODS_ALT);
}

lh_void
terminal_input_code_both_backspaces_are_one_key(lh_test_t *test)
{
    lh_test_check_eq(test, lh_terminal_input_code_get_key(0x08), lh_key_backspace);
    lh_test_check_eq(test, lh_terminal_input_code_get_key(0x7F), lh_key_backspace);
    lh_test_check_eq(test, lh_terminal_input_code_get_key('\t'), lh_key_tab);
    lh_test_check_eq(test, lh_terminal_input_code_get_key(' '), lh_key_other);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(terminal_input_code, ctrl_and_a_letter_is_text_with_the_control_character),
    lh_test_entry_of(terminal_input_code, with_alt_it_is_no_text),
    lh_test_entry_of(terminal_input_code, both_backspaces_are_one_key),
};

const lh_test_list_t lh_core_terminal_input_code_tests = lh_test_list_initializer(entries);
