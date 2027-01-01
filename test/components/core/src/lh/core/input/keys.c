#include <lh/core/input/event.h>
#include <lh/core/input/keys.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

struct bag
{
    lh_input_event_t events[4];
    int count;
};

typedef struct bag bag_t;

lh_void
keys_take(lh_self_ptr self, const lh_input_event_ptr event)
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
input_keys_a_key_emits_only_when_it_changes_and_shift_is_a_modifier(lh_test_t *test)
{
    bag_t got = {0};
    lh_input_keys_t keys;

    lh_input_keys_init(lh_addr_of(keys), 4U);
    lh_input_keys_report(lh_addr_of(keys), lh_key_other, lh_bool_true, 1U, 1U, keys_take,
                         lh_addr_of(got));
    lh_test_check_eq(test, got.count, 0);
    lh_input_keys_report(lh_addr_of(keys), lh_key_enter, lh_bool_false, 28U, 2U, keys_take,
                         lh_addr_of(got));
    lh_test_check_eq(test, got.count, 0);
    lh_input_keys_report(lh_addr_of(keys), lh_key_enter, lh_bool_true, 28U, 3U, keys_take,
                         lh_addr_of(got));
    lh_test_require_eq(test, got.count, 1);
    lh_test_check_eq(test, lh_input_event_get_kind(lh_addr_of(got.events[0])),
                     lh_input_kind_key_down);
    lh_test_check_eq(test, lh_input_event_get_device(lh_addr_of(got.events[0])), 4U);
    lh_test_check_eq(test, lh_input_event_get_key(lh_addr_of(got.events[0])), lh_key_enter);
    lh_test_check_eq(test, lh_input_event_get_scancode(lh_addr_of(got.events[0])), 28U);
    lh_test_check_eq(test, lh_input_event_get_mods(lh_addr_of(got.events[0])), LH_INPUT_MODS_NONE);
    lh_test_check_eq(test, lh_input_event_is_repeat(lh_addr_of(got.events[0])), lh_bool_false);
    got.count = 0;
    lh_input_keys_report(lh_addr_of(keys), lh_key_enter, lh_bool_true, 28U, 4U, keys_take,
                         lh_addr_of(got));
    lh_test_check_eq(test, got.count, 0);
    lh_input_keys_report(lh_addr_of(keys), lh_key_shift, lh_bool_true, 42U, 5U, keys_take,
                         lh_addr_of(got));
    lh_test_require_eq(test, got.count, 1);
    lh_test_check_eq(test, lh_input_event_has_mods(lh_addr_of(got.events[0]), LH_INPUT_MODS_SHIFT),
                     lh_bool_true);
    got.count = 0;
    lh_input_keys_report(lh_addr_of(keys), lh_key_enter, lh_bool_false, 28U, 6U, keys_take,
                         lh_addr_of(got));
    lh_test_require_eq(test, got.count, 1);
    lh_test_check_eq(test, lh_input_event_get_kind(lh_addr_of(got.events[0])),
                     lh_input_kind_key_up);
    lh_test_check_eq(test, lh_input_event_has_mods(lh_addr_of(got.events[0]), LH_INPUT_MODS_SHIFT),
                     lh_bool_true);
    lh_test_check_eq(test, lh_input_keys_is_down(lh_addr_of(keys), lh_key_enter), lh_bool_false);
    lh_test_check_eq(test, lh_input_keys_is_down(lh_addr_of(keys), lh_key_shift), lh_bool_true);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(input_keys, a_key_emits_only_when_it_changes_and_shift_is_a_modifier),
};

const lh_test_list_t lh_core_input_keys_tests = lh_test_list_initializer(entries);
