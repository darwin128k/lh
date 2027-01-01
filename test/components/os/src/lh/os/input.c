#include <lh/core/input/wheel.h>
#include <lh/os/input.h>
#include <lh/os/system/input.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* The slot is the platform kernel's answer, whatever the system is set to on the
   machine that runs the test, and the context is not read. */
lh_void
os_input_the_wheel_lines_are_the_kernels(lh_test_t *test)
{
    int unused = 0;

    lh_test_check_eq(test, lh_os_input_get_wheel_lines(lh_null),
                     lh_os_system_input_get_wheel_lines());
    lh_test_check_eq(test, lh_os_input_get_wheel_lines(&unused),
                     lh_os_system_input_get_wheel_lines());
}

/* It fits the contract: a pointer of the contract's type takes it. */
lh_void
os_input_the_wheel_lines_fill_the_contract(lh_test_t *test)
{
    lh_input_wheel_lines_fn *slot = lh_os_input_get_wheel_lines;

    lh_test_check_eq(test, slot(lh_null), lh_os_input_get_wheel_lines(lh_null));
}

lh_void
os_input_the_wheel_lines_make_a_step_in_range(lh_test_t *test)
{
    const lh_s32_t step = lh_input_wheel_step_of(lh_os_input_get_wheel_lines(lh_null));

    lh_test_check_ge(test, step, 0);
    lh_test_check_le(test, step, lh_input_wheel_step_of(LH_INPUT_WHEEL_LINES_MAX));
}

lh_void
os_input_the_wheel_lines_are_asked_again_and_answer_the_same(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_input_get_wheel_lines(lh_null),
                     lh_os_input_get_wheel_lines(lh_null));
}

/* The three settings the system has are the kernels'; everything else of the config is
   the caller's and stays. */
lh_void
os_input_the_recognizer_config_takes_the_systems_pointer_settings(lh_test_t *test)
{
    lh_input_recognizer_config_t config;

    lh_input_recognizer_config_init_default(&config);
    lh_input_recognizer_config_set_slop(&config, 0xFFFFU);
    lh_input_recognizer_config_set_double_click_ms(&config, 0xFFFFU);
    lh_input_recognizer_config_set_double_click_slop(&config, 0xFFFFU);
    lh_os_input_read_recognizer_config(&config);
    lh_test_check_eq(test, lh_input_recognizer_config_get_slop(&config),
                     lh_os_system_input_get_drag_slop());
    lh_test_check_eq(test, lh_input_recognizer_config_get_double_click_slop(&config),
                     lh_os_system_input_get_double_click_slop());
    lh_test_check_eq(test, lh_input_recognizer_config_get_double_click_ms(&config),
                     lh_os_system_input_get_double_click_ms());
    /* Not the system's. */
    lh_test_check_eq(test, lh_input_recognizer_config_get_long_press_ms(&config), 500U);
    lh_test_check_eq(test, lh_input_recognizer_config_get_swipe_px(&config), 48U);
}

/* Whatever the machine is set to, a drag needs some distance and a double click some
   time: the kernels never hand the recognizer a zero for "the call failed". */
lh_void
os_input_the_systems_pointer_settings_are_never_zero(lh_test_t *test)
{
    lh_test_check_gt(test, lh_os_system_input_get_drag_slop(), 0U);
    lh_test_check_gt(test, lh_os_system_input_get_double_click_slop(), 0U);
    lh_test_check_gt(test, lh_os_system_input_get_double_click_ms(), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_input, the_wheel_lines_are_the_kernels),
    lh_test_entry_of(os_input, the_wheel_lines_fill_the_contract),
    lh_test_entry_of(os_input, the_wheel_lines_make_a_step_in_range),
    lh_test_entry_of(os_input, the_wheel_lines_are_asked_again_and_answer_the_same),
    lh_test_entry_of(os_input, the_recognizer_config_takes_the_systems_pointer_settings),
    lh_test_entry_of(os_input, the_systems_pointer_settings_are_never_zero),
};

const lh_test_list_t lh_os_input_tests = lh_test_list_initializer(entries);
