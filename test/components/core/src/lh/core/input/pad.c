#include <lh/core/input/event.h>
#include <lh/core/input/pad.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

struct bag
{
    lh_input_event_t events[4];
    int count;
};

typedef struct bag bag_t;

lh_void
pad_take(lh_self_ptr self, const lh_input_event_ptr event)
{
    bag_t *got = (bag_t *)self;

    if (got->count >= 4)
    {
        return;
    }
    got->events[got->count] = *event;
    got->count = got->count + 1;
}

lh_void
input_pad_an_axis_and_a_button_emit_only_when_they_change(lh_test_t *test)
{
    bag_t got = {0};
    lh_input_pad_t pad;

    lh_input_pad_init(lh_addr_of(pad), 2U);
    lh_input_pad_report_axis(lh_addr_of(pad), lh_input_axis_left_x, 0, 1U, pad_take,
                             lh_addr_of(got));
    lh_test_check_eq(test, got.count, 0);
    lh_input_pad_report_axis(lh_addr_of(pad), lh_input_axis_left_x, 100, 2U, pad_take,
                             lh_addr_of(got));
    lh_test_require_eq(test, got.count, 1);
    lh_test_check_eq(test, lh_input_event_get_kind(lh_addr_of(got.events[0])),
                     lh_input_kind_controller_axis);
    lh_test_check_eq(test, lh_input_event_get_device(lh_addr_of(got.events[0])), 2U);
    lh_test_check_eq(test, lh_input_event_get_value(lh_addr_of(got.events[0])), 100);
    got.count = 0;
    lh_input_pad_report_axis(lh_addr_of(pad), lh_input_axis_left_x, 100, 3U, pad_take,
                             lh_addr_of(got));
    lh_test_check_eq(test, got.count, 0);
    lh_input_pad_report_button(lh_addr_of(pad), lh_input_button_south, lh_bool_true, 4U, pad_take,
                               lh_addr_of(got));
    lh_test_require_eq(test, got.count, 1);
    lh_test_check_eq(test, lh_input_event_get_kind(lh_addr_of(got.events[0])),
                     lh_input_kind_controller_button_down);
    lh_test_check_eq(test, lh_input_event_get_buttons(lh_addr_of(got.events[0])),
                     lh_input_button_to_mask(lh_input_button_south));
    got.count = 0;
    lh_input_pad_report_button(lh_addr_of(pad), lh_input_button_south, lh_bool_true, 5U, pad_take,
                               lh_addr_of(got));
    lh_test_check_eq(test, got.count, 0);
    lh_input_pad_report_button(lh_addr_of(pad), lh_input_button_south, lh_bool_false, 6U, pad_take,
                               lh_addr_of(got));
    lh_test_require_eq(test, got.count, 1);
    lh_test_check_eq(test, lh_input_event_get_kind(lh_addr_of(got.events[0])),
                     lh_input_kind_controller_button_up);
    lh_test_check_eq(test, lh_input_event_get_buttons(lh_addr_of(got.events[0])), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(input_pad, an_axis_and_a_button_emit_only_when_they_change),
};

const lh_test_list_t lh_core_input_pad_tests = lh_test_list_initializer(entries);
