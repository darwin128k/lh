/**
 * @file recognizer.c
 * @brief ::lh_input_recognizer_t on synthetic events and hand-set ticks: click, double
 *        click, long press, drag, cancel in every phase, focus out, the wrap of the tick,
 *        two pointers at once, the wheel with Shift.
 */

#include <lh/core/input/recognizer.h>
#include <lh/core/input/recognizer/initializer.h>
#include <lh/test/check.h>
#include <lh/test/items.h>
#include <lh/test/list.h>

#define EVENT_LOG_CAPACITY 32U

/* What reached the sink, in order. */
struct event_log
{
    lh_input_event_t events[EVENT_LOG_CAPACITY];
    lh_usize_t events_count;
    lh_input_kind_t kinds[EVENT_LOG_CAPACITY];
    /* The synthesized events only. */
    lh_input_kind_t gestures[EVENT_LOG_CAPACITY];
    int counts[EVENT_LOG_CAPACITY];
    lh_usize_t gestures_count;
};

typedef struct event_log event_log_t;

/* The last event of a kind, or none. */
const lh_input_event_t *
last_event(const event_log_t *self, lh_input_kind_t kind)
{
    for (lh_usize_t i = self->events_count; i > 0U; --i)
    {
        if (self->kinds[i - 1U] == kind)
        {
            return self->events + i - 1U;
        }
    }
    return lh_null;
}

lh_void
record(lh_self_ptr context, const lh_input_event_t *event)
{
    event_log_t *self = (event_log_t *)context;

    if (self->events_count == EVENT_LOG_CAPACITY)
    {
        return;
    }
    self->events[self->events_count] = *event;
    self->kinds[self->events_count++] = lh_input_event_get_kind(event);
    if (lh_input_event_is_synthesized(event))
    {
        self->gestures[self->gestures_count] = lh_input_event_get_kind(event);
        self->counts[self->gestures_count++] = lh_input_event_get_count(event);
    }
}

struct fixture
{
    lh_input_recognizer_t recognizer;
    event_log_t seen;
};

typedef struct fixture fixture_t;

lh_void
fixture_init(fixture_t *self, const lh_input_recognizer_config_t *config)
{
    self->seen.events_count = 0U;
    self->seen.gestures_count = 0U;
    lh_input_recognizer_init(&self->recognizer, config);
}

lh_void
feed_pointer(fixture_t *self, lh_input_kind_t kind, int x, int y, lh_tick_t time, lh_u8_t id,
             lh_input_button_t button)
{
    lh_input_event_t event;

    lh_input_event_init_pointer(&event, kind, lh_input_device_kind_mouse, id,
                                kind == lh_input_kind_pointer_move ? lh_input_button_none : button,
                                lh_input_coord_from_int(x), lh_input_coord_from_int(y), time);
    lh_input_recognizer_feed(&self->recognizer, &event, record, &self->seen);
}

lh_void
feed_down(fixture_t *self, int x, int y, lh_tick_t time, lh_u8_t id, lh_input_button_t button)
{
    feed_pointer(self, lh_input_kind_pointer_down, x, y, time, id, button);
}

lh_void
feed_up(fixture_t *self, int x, int y, lh_tick_t time, lh_u8_t id, lh_input_button_t button)
{
    feed_pointer(self, lh_input_kind_pointer_up, x, y, time, id, button);
}

lh_void
feed_move(fixture_t *self, int x, int y, lh_tick_t time, lh_u8_t id)
{
    feed_pointer(self, lh_input_kind_pointer_move, x, y, time, id, lh_input_button_none);
}

lh_void
feed_plain(fixture_t *self, lh_input_kind_t kind, lh_tick_t time)
{
    lh_input_event_t event;

    lh_input_event_init(&event, kind, lh_input_device_kind_none, time);
    lh_input_recognizer_feed(&self->recognizer, &event, record, &self->seen);
}

lh_void
feed_time(fixture_t *self, lh_tick_t now)
{
    lh_input_recognizer_update(&self->recognizer, now, record, &self->seen);
}

lh_void
input_recognizer_initializer_gives_the_state_init_gives(lh_test_t *test)
{
    lh_input_recognizer_t declared =
        lh_input_recognizer_initializer(lh_input_recognizer_config_default_initializer(),
                                        {lh_input_recognizer_pointer_idle_initializer()});
    lh_input_recognizer_t initialized;

    lh_input_recognizer_init(&initialized, lh_null);
    lh_test_check_eq(
        test, lh_input_recognizer_config_get_slop(lh_input_recognizer_get_config(&declared)),
        lh_input_recognizer_config_get_slop(lh_input_recognizer_get_config(&initialized)));
    lh_test_check_eq(test, lh_input_recognizer_get_phase(&declared, 0U),
                     lh_input_recognizer_phase_idle);
    lh_test_check_eq(test, lh_input_recognizer_get_phase(&initialized, 0U),
                     lh_input_recognizer_phase_idle);
}

lh_void
input_recognizer_config_setters_store_what_they_are_given(lh_test_t *test)
{
    lh_input_recognizer_config_t config;

    lh_input_recognizer_config_init_default(&config);
    lh_input_recognizer_config_set_slop(&config, 9U);
    lh_input_recognizer_config_set_double_click_ms(&config, 700U);
    lh_input_recognizer_config_set_double_click_slop(&config, 3U);
    lh_test_check_eq(test, lh_input_recognizer_config_get_slop(&config), 9U);
    lh_test_check_eq(test, lh_input_recognizer_config_get_double_click_ms(&config), 700U);
    lh_test_check_eq(test, lh_input_recognizer_config_get_double_click_slop(&config), 3U);
    /* The rest stays. */
    lh_test_check_eq(test, lh_input_recognizer_config_get_long_press_ms(&config), 500U);
}

lh_void
input_recognizer_the_named_defaults_are_the_default_config(lh_test_t *test)
{
    lh_input_recognizer_config_t config;

    lh_input_recognizer_config_init_default(&config);
    lh_test_check_eq(test, lh_input_recognizer_config_get_slop(&config),
                     LH_INPUT_RECOGNIZER_SLOP_DEFAULT);
    lh_test_check_eq(test, lh_input_recognizer_config_get_double_click_ms(&config),
                     LH_INPUT_RECOGNIZER_DOUBLE_CLICK_MS_DEFAULT);
    lh_test_check_eq(test, lh_input_recognizer_config_get_double_click_slop(&config),
                     LH_INPUT_RECOGNIZER_DOUBLE_CLICK_SLOP_DEFAULT);
}

lh_void
input_recognizer_defaults(lh_test_t *test)
{
    lh_input_recognizer_config_t config;

    lh_input_recognizer_config_init_default(&config);
    lh_test_check_eq(test, lh_input_recognizer_config_get_slop(&config), 4U);
    lh_test_check_eq(test, lh_input_recognizer_config_get_double_click_ms(&config), 500U);
    lh_test_check_eq(test, lh_input_recognizer_config_get_double_click_slop(&config), 4U);
    lh_test_check_eq(test, lh_input_recognizer_config_get_long_press_ms(&config), 500U);
    lh_test_check_eq(test, lh_input_recognizer_config_get_repeat_delay_ms(&config), 400U);
    lh_test_check_eq(test, lh_input_recognizer_config_get_repeat_rate_ms(&config), 50U);
    lh_test_check_eq(test, lh_input_recognizer_config_get_axis_deadzone(&config), 8000U);
    lh_test_check_eq(test, lh_input_recognizer_config_get_axis_hysteresis(&config), 2000U);
    lh_test_check(test, lh_input_recognizer_config_is_wheel_shift_horizontal(&config));
}

lh_void
input_recognizer_down_and_up_within_the_slop_is_a_click_after_the_up(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 100U, 0U, lh_input_button_primary);
    feed_move(&f, 13, 7, 120U, 0U);
    lh_test_check_eq(test, lh_input_recognizer_get_phase(&f.recognizer, 0U),
                     lh_input_recognizer_phase_pending);
    feed_up(&f, 13, 7, 150U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.kinds, f.seen.events_count, lh_input_kind_t,
                           lh_input_kind_pointer_down, lh_input_kind_pointer_move,
                           lh_input_kind_pointer_up, lh_input_kind_click);
    const lh_input_event_t *click = last_event(&f.seen, lh_input_kind_click);
    lh_test_require_ne(test, click, lh_null);
    lh_test_check_eq(test, lh_input_event_get_count(click), 1U);
    lh_test_check_eq(test, lh_input_event_get_time(click), 150U);
    lh_test_check_eq(test, lh_input_coord_to_int(lh_input_event_get_x(click)), 13);
    lh_test_check_eq(test, lh_input_event_get_button(click), lh_input_button_primary);
    lh_test_check(test, lh_input_event_is_synthesized(click));
    lh_test_check(test, lh_input_event_is_primary(click));
    lh_test_check_eq(test, lh_input_recognizer_get_phase(&f.recognizer, 0U),
                     lh_input_recognizer_phase_idle);
}

lh_void
input_recognizer_two_quick_near_clicks_are_a_double_click_and_a_third_counts_on(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 100U, 0U, lh_input_button_primary);
    feed_up(&f, 10, 10, 150U, 0U, lh_input_button_primary);
    feed_down(&f, 12, 11, 400U, 0U, lh_input_button_primary);
    feed_up(&f, 12, 11, 450U, 0U, lh_input_button_primary);
    feed_down(&f, 11, 11, 700U, 0U, lh_input_button_primary);
    feed_up(&f, 11, 11, 750U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_click, lh_input_kind_click, lh_input_kind_double_click,
                           lh_input_kind_click);
    lh_test_check_items_eq(test, f.seen.counts, f.seen.gestures_count, int, 1, 2, 2, 3);
}

lh_void
input_recognizer_a_slow_or_far_second_click_starts_a_new_series(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 100U, 0U, lh_input_button_primary);
    feed_up(&f, 10, 10, 150U, 0U, lh_input_button_primary);
    feed_down(&f, 10, 10, 651U, 0U, lh_input_button_primary); /* 501 ms after the last click */
    feed_up(&f, 10, 10, 700U, 0U, lh_input_button_primary);
    feed_down(&f, 20, 10, 800U, 0U, lh_input_button_primary); /* 10 px away */
    feed_up(&f, 20, 10, 850U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_click, lh_input_kind_click, lh_input_kind_click);
    lh_test_check_eq(test, lh_input_event_get_count(last_event(&f.seen, lh_input_kind_click)), 1U);
}

lh_void
input_recognizer_another_button_does_not_continue_the_series(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 100U, 0U, lh_input_button_primary);
    feed_up(&f, 10, 10, 150U, 0U, lh_input_button_primary);
    feed_down(&f, 10, 10, 200U, 0U, lh_input_button_secondary);
    feed_up(&f, 10, 10, 250U, 0U, lh_input_button_secondary);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_click, lh_input_kind_click);
    const lh_input_event_t *click = last_event(&f.seen, lh_input_kind_click);
    lh_test_check_eq(test, lh_input_event_get_count(click), 1U);
    lh_test_check_eq(test, lh_input_event_get_button(click), lh_input_button_secondary);
}

lh_void
input_recognizer_a_second_button_while_one_is_held_is_passed_on_and_ignored(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 100U, 0U, lh_input_button_primary);
    feed_down(&f, 10, 10, 110U, 0U, lh_input_button_secondary);
    feed_up(&f, 10, 10, 120U, 0U, lh_input_button_secondary);
    lh_test_check_eq(test, f.seen.gestures_count, 0U);
    feed_up(&f, 10, 10, 130U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_click);
    lh_test_check_eq(test, f.seen.events_count, 5U);
}

lh_void
input_recognizer_held_still_is_a_long_press_on_update_and_then_no_click(lh_test_t *test)
{
    lh_tick_t due = 0U;

    fixture_t f;

    fixture_init(&f, lh_null);
    feed_down(&f, 10, 10, 1000U, 0U, lh_input_button_primary);
    lh_test_require(test, lh_input_recognizer_get_next_deadline(&f.recognizer, &due));
    lh_test_check_eq(test, due, 1500U);
    feed_time(&f, 1499U);
    lh_test_check_eq(test, f.seen.gestures_count, 0U);
    feed_time(&f, 1500U);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_long_press);
    lh_test_check_eq(test, lh_input_recognizer_get_phase(&f.recognizer, 0U),
                     lh_input_recognizer_phase_holding);
    lh_test_check(test, !lh_input_recognizer_get_next_deadline(&f.recognizer, &due));
    feed_time(&f, 2000U);
    feed_up(&f, 10, 10, 2100U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_long_press);
    const lh_input_event_t *long_press = last_event(&f.seen, lh_input_kind_long_press);
    lh_test_check_eq(test, lh_input_coord_to_int(lh_input_event_get_x(long_press)), 10);
    lh_test_check_eq(test, lh_input_event_get_buttons(long_press),
                     lh_input_button_to_mask(lh_input_button_primary));
}

lh_void
input_recognizer_a_late_event_sends_the_long_press_it_passed_first(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 1000U, 0U, lh_input_button_primary);
    feed_up(&f, 10, 10, 1600U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.kinds, f.seen.events_count, lh_input_kind_t,
                           lh_input_kind_pointer_down, lh_input_kind_long_press,
                           lh_input_kind_pointer_up);
}

lh_void
input_recognizer_a_long_press_across_the_wrap_of_the_tick(lh_test_t *test)
{
    lh_tick_t due = 0U;

    fixture_t f;

    fixture_init(&f, lh_null);
    feed_down(&f, 10, 10, 0xFFFFFF00U, 0U, lh_input_button_primary);
    lh_test_require(test, lh_input_recognizer_get_next_deadline(&f.recognizer, &due));
    lh_test_check_eq(test, due, 0xFFFFFF00U + 500U);
    feed_time(&f, 0xFFFFFFFFU);
    feed_time(&f, 0x10U);
    lh_test_check_eq(test, f.seen.gestures_count, 0U);
    feed_time(&f, 0xF4U); /* 500 ms after the press */
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_long_press);
}

lh_void
input_recognizer_long_press_off_keeps_a_slow_press_a_click(lh_test_t *test)
{
    lh_input_recognizer_config_t config = lh_input_recognizer_config_initializer(
        4U, 500U, 4U, 0U, 400U, 50U, 8000U, 2000U, 48U, lh_bool_true);
    fixture_t f;

    fixture_init(&f, &config);
    lh_tick_t due = 0U;

    feed_down(&f, 10, 10, 0U, 0U, lh_input_button_primary);
    lh_test_check(test, !lh_input_recognizer_get_next_deadline(&f.recognizer, &due));
    feed_time(&f, 60000U);
    feed_up(&f, 10, 10, 60000U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_click);
}

lh_void
input_recognizer_moving_past_the_slop_drags_and_reports_each_distance(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 100U, 0U, lh_input_button_primary);
    feed_move(&f, 15, 10, 110U, 0U);
    lh_test_check(test, lh_input_recognizer_is_dragging(&f.recognizer, 0U));
    feed_move(&f, 15, 10, 115U, 0U); /* no distance, no drag event */
    feed_move(&f, 20, 7, 120U, 0U);
    feed_up(&f, 22, 7, 130U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_drag_begin, lh_input_kind_drag, lh_input_kind_drag_end);
    int across[3] = {0};
    int down[3] = {0};
    lh_usize_t count = 0U;
    for (lh_usize_t i = 0; i < f.seen.events_count; ++i)
    {
        if (lh_input_event_is_synthesized(&f.seen.events[i]))
        {
            lh_test_require_lt(test, count, 3U);
            across[count] = lh_input_event_get_dx(&f.seen.events[i]) / LH_INPUT_COORD_ONE;
            down[count++] = lh_input_event_get_dy(&f.seen.events[i]) / LH_INPUT_COORD_ONE;
        }
    }
    lh_test_check_items_eq(test, across, count, int, 5, 5, 2);
    lh_test_check_items_eq(test, down, count, int, 0, -3, 0);
    lh_test_check(test, !lh_input_recognizer_is_dragging(&f.recognizer, 0U));
    lh_test_check(test, !lh_input_event_is_cancelled(last_event(&f.seen, lh_input_kind_drag_end)));
}

lh_void
input_recognizer_a_drag_ends_any_click_series(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 100U, 0U, lh_input_button_primary);
    feed_up(&f, 10, 10, 110U, 0U, lh_input_button_primary);
    feed_down(&f, 10, 10, 200U, 0U, lh_input_button_primary);
    feed_move(&f, 30, 10, 210U, 0U);
    feed_up(&f, 30, 10, 220U, 0U, lh_input_button_primary);
    feed_down(&f, 30, 10, 300U, 0U, lh_input_button_primary);
    feed_up(&f, 30, 10, 310U, 0U, lh_input_button_primary);
    lh_test_check_eq(test, lh_input_event_get_count(last_event(&f.seen, lh_input_kind_click)), 1U);
}

lh_void
input_recognizer_a_long_press_may_still_turn_into_a_drag(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 0U, 0U, lh_input_button_primary);
    feed_time(&f, 500U);
    feed_move(&f, 30, 10, 600U, 0U);
    feed_up(&f, 30, 10, 700U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_long_press, lh_input_kind_drag_begin,
                           lh_input_kind_drag_end);
}

lh_void
input_recognizer_cancel_while_pending_is_no_click(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 0U, 0U, lh_input_button_primary);
    feed_pointer(&f, lh_input_kind_pointer_cancel, 10, 10, 10U, 0U, lh_input_button_primary);
    feed_up(&f, 10, 10, 20U, 0U, lh_input_button_primary);
    lh_test_check_eq(test, f.seen.gestures_count, 0U);
    lh_test_check_eq(test, lh_input_recognizer_get_phase(&f.recognizer, 0U),
                     lh_input_recognizer_phase_idle);
}

lh_void
input_recognizer_cancel_while_holding_is_nothing_more(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 0U, 0U, lh_input_button_primary);
    feed_time(&f, 500U);
    feed_pointer(&f, lh_input_kind_pointer_cancel, 10, 10, 600U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_long_press);
    lh_test_check_eq(test, lh_input_recognizer_get_phase(&f.recognizer, 0U),
                     lh_input_recognizer_phase_idle);
}

lh_void
input_recognizer_cancel_while_dragging_ends_the_drag_cancelled(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 0U, 0U, lh_input_button_primary);
    feed_move(&f, 30, 10, 10U, 0U);
    feed_pointer(&f, lh_input_kind_pointer_cancel, 30, 10, 20U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.kinds, f.seen.events_count, lh_input_kind_t,
                           lh_input_kind_pointer_down, lh_input_kind_pointer_move,
                           lh_input_kind_drag_begin, lh_input_kind_pointer_cancel,
                           lh_input_kind_drag_end);
    lh_test_check(test, lh_input_event_is_cancelled(last_event(&f.seen, lh_input_kind_drag_end)));
}

lh_void
input_recognizer_focus_out_cancels_every_pointer_down(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 0U, 0U, lh_input_button_primary);
    feed_down(&f, 50, 50, 0U, 1U, lh_input_button_primary);
    feed_move(&f, 80, 50, 5U, 1U);
    feed_plain(&f, lh_input_kind_focus_out, 10U);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_drag_begin, lh_input_kind_pointer_cancel,
                           lh_input_kind_pointer_cancel, lh_input_kind_drag_end);
    lh_test_check(test,
                  lh_input_event_is_cancelled(last_event(&f.seen, lh_input_kind_pointer_cancel)));
    lh_test_check_eq(
        test, lh_input_event_get_pointer(last_event(&f.seen, lh_input_kind_pointer_cancel)), 1U);
    feed_up(&f, 10, 10, 20U, 0U, lh_input_button_primary);
    lh_test_check_eq(test, last_event(&f.seen, lh_input_kind_click), lh_null);
}

lh_void
input_recognizer_focus_out_with_nothing_down_sends_nothing_more(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_plain(&f, lh_input_kind_focus_out, 10U);
    lh_test_check_items_eq(test, f.seen.kinds, f.seen.events_count, lh_input_kind_t,
                           lh_input_kind_focus_out);
}

lh_void
input_recognizer_reset_cancels_and_forgets_the_series(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 0U, 0U, lh_input_button_primary);
    feed_up(&f, 10, 10, 10U, 0U, lh_input_button_primary);
    feed_down(&f, 10, 10, 20U, 0U, lh_input_button_primary);
    lh_input_recognizer_reset(&f.recognizer, 30U, record, &f.seen);
    lh_test_check_eq(test, last_event(&f.seen, lh_input_kind_pointer_cancel) != lh_null,
                     lh_bool_true);
    feed_down(&f, 10, 10, 40U, 0U, lh_input_button_primary);
    feed_up(&f, 10, 10, 50U, 0U, lh_input_button_primary);
    lh_test_check_eq(test, lh_input_event_get_count(last_event(&f.seen, lh_input_kind_click)), 1U);
}

lh_void
input_recognizer_forget_drops_every_gesture_and_sends_nothing(lh_test_t *test)
{
    lh_input_recognizer_config_t config = lh_input_recognizer_config_initializer(
        4U, 500U, 4U, 123U, 400U, 50U, 8000U, 2000U, 48U, lh_bool_true);
    fixture_t f;

    fixture_init(&f, &config);

    feed_down(&f, 10, 10, 0U, 0U, lh_input_button_primary);
    feed_move(&f, 40, 10, 10U, 0U);
    const lh_usize_t before = f.seen.events_count;
    lh_input_recognizer_forget(&f.recognizer);
    /* No cancel, no drag end. */
    lh_test_check_eq(test, f.seen.events_count, before);
    lh_test_check_eq(test, lh_input_recognizer_get_phase(&f.recognizer, 0U),
                     lh_input_recognizer_phase_idle);
    lh_tick_t deadline = 0U;
    lh_test_check(test, !lh_input_recognizer_get_next_deadline(&f.recognizer, &deadline));
    /* The config stays. */
    lh_test_check_eq(
        test,
        lh_input_recognizer_config_get_long_press_ms(lh_input_recognizer_get_config(&f.recognizer)),
        123U);
    feed_up(&f, 40, 10, 20U, 0U, lh_input_button_primary);
    /* The drag was forgotten. */
    lh_test_check_eq(test, last_event(&f.seen, lh_input_kind_drag_end), lh_null);
    lh_test_check_eq(test, last_event(&f.seen, lh_input_kind_click), lh_null);
}

lh_void
input_recognizer_forget_ends_the_click_series(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 0U, 0U, lh_input_button_primary);
    feed_up(&f, 10, 10, 10U, 0U, lh_input_button_primary);
    lh_input_recognizer_forget(&f.recognizer);
    feed_down(&f, 10, 10, 20U, 0U, lh_input_button_primary);
    feed_up(&f, 10, 10, 30U, 0U, lh_input_button_primary);
    lh_test_check_eq(test, lh_input_event_get_count(last_event(&f.seen, lh_input_kind_click)), 1U);
}

lh_void
input_recognizer_two_pointers_are_independent(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 0U, 0U, lh_input_button_primary);
    feed_down(&f, 100, 100, 5U, 1U, lh_input_button_primary);
    feed_move(&f, 130, 100, 10U, 1U);
    feed_up(&f, 10, 10, 20U, 0U, lh_input_button_primary);
    feed_up(&f, 130, 100, 30U, 1U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_drag_begin, lh_input_kind_click, lh_input_kind_drag_end);
    const lh_input_event_t *click = last_event(&f.seen, lh_input_kind_click);
    lh_test_check_eq(test, lh_input_event_get_pointer(click), 0U);
    lh_test_check_eq(test, lh_input_event_get_pointer(last_event(&f.seen, lh_input_kind_drag_end)),
                     1U);
    lh_test_check(test, !lh_input_event_is_primary(last_event(&f.seen, lh_input_kind_drag_end)));
}

lh_void
input_recognizer_a_pointer_id_past_the_limit_is_passed_on_without_gestures(lh_test_t *test)
{
    const lh_u8_t id = LH_INPUT_POINTER_MAX;

    fixture_t f;

    fixture_init(&f, lh_null);
    feed_down(&f, 10, 10, 0U, id, lh_input_button_primary);
    feed_up(&f, 10, 10, 10U, id, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.kinds, f.seen.events_count, lh_input_kind_t,
                           lh_input_kind_pointer_down, lh_input_kind_pointer_up);
    lh_test_check_eq(test, lh_input_recognizer_get_phase(&f.recognizer, id),
                     lh_input_recognizer_phase_idle);
}

lh_void
input_recognizer_a_synthesized_event_fed_back_is_passed_on_and_not_recognized(lh_test_t *test)
{
    lh_input_event_t event;

    lh_input_event_init_pointer(&event, lh_input_kind_pointer_down, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, 0, 0, 0U);
    lh_input_event_set_flags(&event, LH_INPUT_FLAG_SYNTHESIZED);
    fixture_t f;

    fixture_init(&f, lh_null);
    lh_input_recognizer_feed(&f.recognizer, &event, record, &f.seen);
    lh_test_check_eq(test, f.seen.events_count, 1U);
    lh_test_check_eq(test, lh_input_recognizer_get_phase(&f.recognizer, 0U),
                     lh_input_recognizer_phase_idle);
}

lh_void
input_recognizer_shift_turns_a_vertical_wheel_sideways(lh_test_t *test)
{
    lh_input_event_t event;

    lh_input_event_init_wheel(&event, 0, 0, 0, LH_INPUT_WHEEL_NOTCH, 0U);
    lh_input_event_set_mods(&event, LH_INPUT_MODS_SHIFT);
    fixture_t f;

    fixture_init(&f, lh_null);
    lh_input_recognizer_feed(&f.recognizer, &event, record, &f.seen);
    lh_input_event_set_mods(&event, LH_INPUT_MODS_NONE);
    lh_input_recognizer_feed(&f.recognizer, &event, record, &f.seen);
    lh_test_require_eq(test, f.seen.events_count, 2U);
    lh_test_check_eq(test, lh_input_event_get_dx(&f.seen.events[0]), LH_INPUT_WHEEL_NOTCH);
    lh_test_check_eq(test, lh_input_event_get_dy(&f.seen.events[0]), 0);
    lh_test_check_eq(test, lh_input_event_get_dx(&f.seen.events[1]), 0);
    lh_test_check_eq(test, lh_input_event_get_dy(&f.seen.events[1]), LH_INPUT_WHEEL_NOTCH);
}

lh_void
input_recognizer_shift_policy_off_leaves_the_wheel_alone(lh_test_t *test)
{
    lh_input_recognizer_config_t config = lh_input_recognizer_config_initializer(
        4U, 500U, 4U, 500U, 400U, 50U, 8000U, 2000U, 48U, lh_bool_false);
    fixture_t f;

    fixture_init(&f, &config);
    lh_input_event_t event;

    lh_input_event_init_wheel(&event, 0, 0, 0, LH_INPUT_WHEEL_NOTCH, 0U);
    lh_input_event_set_mods(&event, LH_INPUT_MODS_SHIFT);
    lh_input_recognizer_feed(&f.recognizer, &event, record, &f.seen);
    lh_test_require_eq(test, f.seen.events_count, 1U);
    lh_test_check_eq(test, lh_input_event_get_dy(&f.seen.events[0]), LH_INPUT_WHEEL_NOTCH);
}

lh_void
input_recognizer_the_earliest_deadline_of_several_presses(lh_test_t *test)
{
    lh_tick_t due = 0U;

    fixture_t f;

    fixture_init(&f, lh_null);
    feed_down(&f, 10, 10, 300U, 0U, lh_input_button_primary);
    feed_down(&f, 50, 50, 100U, 1U, lh_input_button_primary);
    lh_test_require(test, lh_input_recognizer_get_next_deadline(&f.recognizer, &due));
    lh_test_check_eq(test, due, 600U);
}

lh_void
input_recognizer_a_long_drag_released_is_a_swipe(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);

    feed_down(&f, 10, 10, 0U, 0U, lh_input_button_primary);
    feed_move(&f, 70, 10, 10U, 0U);
    feed_up(&f, 80, 10, 20U, 0U, lh_input_button_primary);
    lh_test_check_items_eq(test, f.seen.gestures, f.seen.gestures_count, lh_input_kind_t,
                           lh_input_kind_drag_begin, lh_input_kind_drag_end, lh_input_kind_swipe);
    lh_test_check_eq(
        test, lh_input_event_get_dx(last_event(&f.seen, lh_input_kind_swipe)) / LH_INPUT_COORD_ONE,
        70);
}

lh_void
input_recognizer_an_arrow_and_the_south_button_are_steps(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);
    lh_input_event_t key;
    lh_input_event_t button;

    lh_input_event_init_key(&key, lh_key_left, lh_bool_true, lh_bool_false, 0U, 1U);
    lh_input_recognizer_feed(&f.recognizer, &key, record, &f.seen);
    lh_test_require_ne(test, last_event(&f.seen, lh_input_kind_navigate), lh_null);
    lh_test_check_eq(test, lh_input_event_get_dx(last_event(&f.seen, lh_input_kind_navigate)), -1);
    lh_input_event_init_controller_button(&button, 1U, lh_input_button_south, lh_bool_true, 2U);
    lh_input_recognizer_feed(&f.recognizer, &button, record, &f.seen);
    lh_test_check_ne(test, last_event(&f.seen, lh_input_kind_activate), lh_null);
}

lh_void
input_recognizer_a_stick_inside_the_dead_zone_is_centered(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);
    lh_input_event_t axis;

    lh_input_event_init_controller_axis(&axis, 0U, lh_input_axis_left_x, 100, 0U);
    lh_input_recognizer_feed(&f.recognizer, &axis, record, &f.seen);
    lh_test_check_eq(test, f.seen.events_count, 0U);
    lh_input_event_init_controller_axis(&axis, 0U, lh_input_axis_left_x, 9000, 1U);
    lh_input_recognizer_feed(&f.recognizer, &axis, record, &f.seen);
    lh_test_require_eq(test, f.seen.events_count, 1U);
    lh_test_check_eq(test, lh_input_event_get_value(&f.seen.events[0]), 9000);
    lh_input_event_init_controller_axis(&axis, 0U, lh_input_axis_left_x, 7000, 2U);
    lh_input_recognizer_feed(&f.recognizer, &axis, record, &f.seen);
    lh_test_require_eq(test, f.seen.events_count, 2U);
    lh_test_check_eq(test, lh_input_event_get_value(&f.seen.events[1]), 7000);
    lh_input_event_init_controller_axis(&axis, 0U, lh_input_axis_left_x, 5000, 3U);
    lh_input_recognizer_feed(&f.recognizer, &axis, record, &f.seen);
    lh_test_require_eq(test, f.seen.events_count, 3U);
    lh_test_check_eq(test, lh_input_event_get_value(&f.seen.events[2]), 0);
}

lh_void
input_recognizer_a_held_south_button_repeats(lh_test_t *test)
{
    fixture_t f;

    fixture_init(&f, lh_null);
    lh_input_event_t button;

    lh_input_event_init_controller_button(&button, 0U, lh_input_button_south, lh_bool_true, 0U);
    lh_input_recognizer_feed(&f.recognizer, &button, record, &f.seen);
    f.seen.events_count = 0U;
    feed_time(&f, 399U);
    lh_test_check_eq(test, f.seen.events_count, 0U);
    feed_time(&f, 400U);
    lh_test_require_ge(test, f.seen.events_count, 2U);
    lh_test_check_eq(test, lh_input_event_get_kind(&f.seen.events[0]),
                     lh_input_kind_controller_button_down);
    lh_test_check_eq(test, lh_input_event_is_repeat(&f.seen.events[0]), lh_bool_true);
    lh_test_check_eq(test, lh_input_event_get_kind(&f.seen.events[1]), lh_input_kind_activate);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(input_recognizer, initializer_gives_the_state_init_gives),
    lh_test_entry_of(input_recognizer, config_setters_store_what_they_are_given),
    lh_test_entry_of(input_recognizer, the_named_defaults_are_the_default_config),
    lh_test_entry_of(input_recognizer, defaults),
    lh_test_entry_of(input_recognizer, down_and_up_within_the_slop_is_a_click_after_the_up),
    lh_test_entry_of(input_recognizer,
                     two_quick_near_clicks_are_a_double_click_and_a_third_counts_on),
    lh_test_entry_of(input_recognizer, a_slow_or_far_second_click_starts_a_new_series),
    lh_test_entry_of(input_recognizer, another_button_does_not_continue_the_series),
    lh_test_entry_of(input_recognizer, a_second_button_while_one_is_held_is_passed_on_and_ignored),
    lh_test_entry_of(input_recognizer, held_still_is_a_long_press_on_update_and_then_no_click),
    lh_test_entry_of(input_recognizer, a_late_event_sends_the_long_press_it_passed_first),
    lh_test_entry_of(input_recognizer, a_long_press_across_the_wrap_of_the_tick),
    lh_test_entry_of(input_recognizer, long_press_off_keeps_a_slow_press_a_click),
    lh_test_entry_of(input_recognizer, moving_past_the_slop_drags_and_reports_each_distance),
    lh_test_entry_of(input_recognizer, a_drag_ends_any_click_series),
    lh_test_entry_of(input_recognizer, a_long_press_may_still_turn_into_a_drag),
    lh_test_entry_of(input_recognizer, cancel_while_pending_is_no_click),
    lh_test_entry_of(input_recognizer, cancel_while_holding_is_nothing_more),
    lh_test_entry_of(input_recognizer, cancel_while_dragging_ends_the_drag_cancelled),
    lh_test_entry_of(input_recognizer, focus_out_cancels_every_pointer_down),
    lh_test_entry_of(input_recognizer, focus_out_with_nothing_down_sends_nothing_more),
    lh_test_entry_of(input_recognizer, reset_cancels_and_forgets_the_series),
    lh_test_entry_of(input_recognizer, forget_drops_every_gesture_and_sends_nothing),
    lh_test_entry_of(input_recognizer, forget_ends_the_click_series),
    lh_test_entry_of(input_recognizer, two_pointers_are_independent),
    lh_test_entry_of(input_recognizer, a_pointer_id_past_the_limit_is_passed_on_without_gestures),
    lh_test_entry_of(input_recognizer,
                     a_synthesized_event_fed_back_is_passed_on_and_not_recognized),
    lh_test_entry_of(input_recognizer, shift_turns_a_vertical_wheel_sideways),
    lh_test_entry_of(input_recognizer, shift_policy_off_leaves_the_wheel_alone),
    lh_test_entry_of(input_recognizer, the_earliest_deadline_of_several_presses),
    lh_test_entry_of(input_recognizer, a_long_drag_released_is_a_swipe),
    lh_test_entry_of(input_recognizer, an_arrow_and_the_south_button_are_steps),
    lh_test_entry_of(input_recognizer, a_stick_inside_the_dead_zone_is_centered),
    lh_test_entry_of(input_recognizer, a_held_south_button_repeats),
};

const lh_test_list_t lh_core_input_recognizer_tests = lh_test_list_initializer(entries);
