#include <lh/core/input/wheel.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* The default is what a view scrolled before it asked the system, so it has to stay 40,
   and the default three lines have to make exactly that - not 39 or 42 from a line
   height rounded to a whole unit. */
lh_void
input_wheel_the_default_lines_are_the_default_step(lh_test_t *test)
{
    lh_test_check_eq(test, LH_INPUT_WHEEL_STEP_DEFAULT, 40);
    lh_test_check_eq(test, LH_INPUT_WHEEL_LINES_DEFAULT, 3);
    lh_test_check_eq(test, lh_input_wheel_step_of(LH_INPUT_WHEEL_LINES_DEFAULT),
                     LH_INPUT_WHEEL_STEP_DEFAULT);
}

lh_void
input_wheel_a_line_is_forty_thirds_cut_towards_zero(lh_test_t *test)
{
    lh_test_check_eq(test, lh_input_wheel_step_of(1U), 13);
    lh_test_check_eq(test, lh_input_wheel_step_of(2U), 26);
    lh_test_check_eq(test, lh_input_wheel_step_of(5U), 66);
    /* Twice the default lines, twice the step. */
    lh_test_check_eq(test, lh_input_wheel_step_of(6U), 80);
    lh_test_check_eq(test, lh_input_wheel_step_of(LH_INPUT_WHEEL_LINES_PAGE), 266);
}

lh_void
input_wheel_no_lines_scroll_nothing(lh_test_t *test)
{
    /* The system is set not to scroll. */
    lh_test_check_eq(test, lh_input_wheel_step_of(0U), 0);
}

lh_void
input_wheel_more_lines_than_the_most_count_as_the_most(lh_test_t *test)
{
    const lh_s32_t most = lh_input_wheel_step_of(LH_INPUT_WHEEL_LINES_MAX);

    lh_test_check_eq(test, most, 1333);
    lh_test_check_eq(test, lh_input_wheel_step_of(LH_INPUT_WHEEL_LINES_MAX + 1U), most);
    /* A raw WHEEL_PAGESCROLL must not overflow the step. */
    lh_test_check_eq(test, lh_input_wheel_step_of(0xFFFFFFFFU), most);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(input_wheel, the_default_lines_are_the_default_step),
    lh_test_entry_of(input_wheel, a_line_is_forty_thirds_cut_towards_zero),
    lh_test_entry_of(input_wheel, no_lines_scroll_nothing),
    lh_test_entry_of(input_wheel, more_lines_than_the_most_count_as_the_most),
};

const lh_test_list_t lh_core_input_wheel_tests = lh_test_list_initializer(entries);
