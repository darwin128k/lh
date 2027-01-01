#include <lh/core/input/recognizer/config/defaults.h>
#include <lh/core/input/wheel.h>
#include <lh/os/system/input.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* The driver's increment is not read (that needs libinput or evdev), so a notch is the
   default lines - and the test says so, so a kernel that starts reading the driver has
   to change it. */
lh_void
os_system_unix_input_the_driver_is_not_read_so_a_notch_is_the_default_lines(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_input_get_wheel_lines(),
                     (lh_u32_t)LH_INPUT_WHEEL_LINES_DEFAULT);
}

/* X keeps no drag threshold and no double click (each toolkit has its own), so the
   kernel answers lh's defaults. */
lh_void
os_system_unix_input_x_keeps_no_pointer_settings_so_they_are_the_defaults(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_input_get_drag_slop(),
                     (lh_u32_t)LH_INPUT_RECOGNIZER_SLOP_DEFAULT);
    lh_test_check_eq(test, lh_os_system_input_get_double_click_slop(),
                     (lh_u32_t)LH_INPUT_RECOGNIZER_DOUBLE_CLICK_SLOP_DEFAULT);
    lh_test_check_eq(test, lh_os_system_input_get_double_click_ms(),
                     (lh_u32_t)LH_INPUT_RECOGNIZER_DOUBLE_CLICK_MS_DEFAULT);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_system_unix_input, the_driver_is_not_read_so_a_notch_is_the_default_lines),
    lh_test_entry_of(os_system_unix_input, x_keeps_no_pointer_settings_so_they_are_the_defaults),
};

const lh_test_list_t lh_os_system_unix_input_tests = lh_test_list_initializer(entries);
