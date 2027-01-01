#include <lh/core/input/event.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* Backend-private (src/lh/os/system/posix/input.h), so declared here: the test
   includes only the public tree. */
lh_input_button_t
lh_os_system_posix_input_button_of(lh_u32_t xbutton);
lh_s32_t
lh_os_system_posix_input_wheel_increment_of(lh_u32_t xbutton);
lh_bool_t
lh_os_system_posix_input_wheel_of(lh_u32_t xbutton, lh_s32_t *dx, lh_s32_t *dy);
lh_input_mods_t
lh_os_system_posix_input_mods_of(lh_u32_t state);
lh_u32_t
lh_os_system_posix_input_buttons_of(lh_u32_t state);

lh_void
os_system_posix_input_x_numbers_its_buttons_left_middle_right(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_posix_input_button_of(1U), lh_input_button_primary);
    /* 2 is the middle button, not the right one. */
    lh_test_check_eq(test, lh_os_system_posix_input_button_of(2U), lh_input_button_middle);
    lh_test_check_eq(test, lh_os_system_posix_input_button_of(3U), lh_input_button_secondary);
    lh_test_check_eq(test, lh_os_system_posix_input_button_of(8U), lh_input_button_back);
    lh_test_check_eq(test, lh_os_system_posix_input_button_of(9U), lh_input_button_forward);
    /* The wheel. */
    lh_test_check_eq(test, lh_os_system_posix_input_button_of(4U), lh_input_button_none);
}

/* Core X11 has no increment: buttons 4..7 come one press a notch, so every press is a
   whole notch and nothing else carries one. */
lh_void
os_system_posix_input_a_core_wheel_press_is_one_whole_notch(lh_test_t *test)
{
    for (lh_u32_t xbutton = 4U; xbutton <= 7U; ++xbutton)
    {
        lh_test_at(test, xbutton);
        lh_test_check_eq(test, lh_os_system_posix_input_wheel_increment_of(xbutton),
                         LH_INPUT_WHEEL_NOTCH);
    }
    lh_test_check_eq(test, lh_os_system_posix_input_wheel_increment_of(1U), 0);
    lh_test_check_eq(test, lh_os_system_posix_input_wheel_increment_of(3U), 0);
    /* Back is no wheel. */
    lh_test_check_eq(test, lh_os_system_posix_input_wheel_increment_of(8U), 0);
}

lh_void
os_system_posix_input_a_wheel_button_is_one_notch_positive_up_and_left(lh_test_t *test)
{
    lh_s32_t dx = 7;
    lh_s32_t dy = 7;

    lh_test_check(test, lh_os_system_posix_input_wheel_of(4U, &dx, &dy));
    lh_test_check_eq(test, dx, 0);
    lh_test_check_eq(test, dy, LH_INPUT_WHEEL_NOTCH);
    lh_test_check(test, lh_os_system_posix_input_wheel_of(5U, &dx, &dy));
    lh_test_check_eq(test, dy, -LH_INPUT_WHEEL_NOTCH);
    lh_test_check(test, lh_os_system_posix_input_wheel_of(6U, &dx, &dy));
    lh_test_check_eq(test, dx, LH_INPUT_WHEEL_NOTCH);
    lh_test_check_eq(test, dy, 0);
    lh_test_check(test, lh_os_system_posix_input_wheel_of(7U, &dx, &dy));
    lh_test_check_eq(test, dx, -LH_INPUT_WHEEL_NOTCH);
    lh_test_check(test, !lh_os_system_posix_input_wheel_of(1U, &dx, &dy));
    lh_test_check_eq(test, dx, 0);
    lh_test_check_eq(test, dy, 0);
}

lh_void
os_system_posix_input_the_state_mask_reads_as_modifiers(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_posix_input_mods_of(0U), LH_INPUT_MODS_NONE);
    lh_test_check_eq(test, lh_os_system_posix_input_mods_of(1U << 0), LH_INPUT_MODS_SHIFT);
    lh_test_check_eq(test, lh_os_system_posix_input_mods_of(1U << 2), LH_INPUT_MODS_CONTROL);
    /* Mod1. */
    lh_test_check_eq(test, lh_os_system_posix_input_mods_of(1U << 3), LH_INPUT_MODS_ALT);
    /* Mod4. */
    lh_test_check_eq(test, lh_os_system_posix_input_mods_of(1U << 6), LH_INPUT_MODS_META);
    /* Lock. */
    lh_test_check_eq(test, lh_os_system_posix_input_mods_of(1U << 1), LH_INPUT_MODS_CAPS_LOCK);
    /* Mod2. */
    lh_test_check_eq(test, lh_os_system_posix_input_mods_of(1U << 4), LH_INPUT_MODS_NUM_LOCK);
}

lh_void
os_system_posix_input_the_state_mask_reads_as_buttons_held(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_posix_input_buttons_of(0U), 0U);
    lh_test_check_eq(test, lh_os_system_posix_input_buttons_of(1U << 8),
                     lh_input_button_to_mask(lh_input_button_primary));
    lh_test_check_eq(test, lh_os_system_posix_input_buttons_of(1U << 9),
                     lh_input_button_to_mask(lh_input_button_middle));
    lh_test_check_eq(test, lh_os_system_posix_input_buttons_of(1U << 10),
                     lh_input_button_to_mask(lh_input_button_secondary));
    /* Shift is no button. */
    lh_test_check_eq(test, lh_os_system_posix_input_buttons_of(1U << 0), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_system_posix_input, x_numbers_its_buttons_left_middle_right),
    lh_test_entry_of(os_system_posix_input, a_core_wheel_press_is_one_whole_notch),
    lh_test_entry_of(os_system_posix_input, a_wheel_button_is_one_notch_positive_up_and_left),
    lh_test_entry_of(os_system_posix_input, the_state_mask_reads_as_modifiers),
    lh_test_entry_of(os_system_posix_input, the_state_mask_reads_as_buttons_held),
};

const lh_test_list_t lh_os_system_posix_input_tests = lh_test_list_initializer(entries);
