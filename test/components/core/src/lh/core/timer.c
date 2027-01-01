#include <lh/core/timer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

struct fire_log
{
    int count;
    lh_u8_t order[8];
};

typedef struct fire_log fire_log_t;

lh_void
on_fire(lh_timer_t *self, lh_ptr context)
{
    fire_log_t *log = (fire_log_t *)context;

    /* A count past the room shows in the check of the count. */
    if (log->count < 8)
    {
        log->order[log->count] = lh_timer_get_priority(self);
    }
    ++log->count;
}

lh_void
on_nop(lh_timer_t *self, lh_ptr context)
{
    (lh_void) self;
    (lh_void) context;
}

lh_void
timer_priority_compare_suite(lh_test_t *test)
{
    lh_timer_group_t group = {0};
    lh_timer_t low = {0};
    lh_timer_t high = {0};

    lh_timer_group_init(lh_addr_of(group));
    lh_timer_init(lh_addr_of(low));
    lh_timer_init(lh_addr_of(high));

    lh_timer_start(lh_addr_of(group), lh_addr_of(low), 10, lh_bool_true, 1, on_nop, lh_null, 0);
    lh_timer_start(lh_addr_of(group), lh_addr_of(high), 10, lh_bool_true, 5, on_nop, lh_null, 0);

    lh_test_check_eq(test, lh_timer_get_priority(lh_addr_of(low)), 1);
    lh_test_check_eq(test, lh_timer_get_priority(lh_addr_of(high)), 5);
    lh_test_check_eq(test, lh_timer_priority_equals(lh_addr_of(low), lh_addr_of(high)),
                     lh_bool_false);
    lh_test_check_eq(test, lh_timer_priority_is_less(lh_addr_of(low), lh_addr_of(high)),
                     lh_bool_true);
    lh_test_check_eq(test, lh_timer_priority_is_greater(lh_addr_of(high), lh_addr_of(low)),
                     lh_bool_true);
    lh_test_check_eq(test, lh_timer_priority_is_at_least(lh_addr_of(high), lh_addr_of(low)),
                     lh_bool_true);
    lh_test_check_eq(test, lh_timer_priority_is_at_least(lh_addr_of(low), lh_addr_of(high)),
                     lh_bool_false);
    lh_test_check_lt(test,
                     lh_timer_cmp_priority(lh_timer_get_node_mut(lh_addr_of(high)),
                                           lh_timer_get_node_mut(lh_addr_of(low)), lh_null),
                     0);

    lh_timer_deinit(lh_addr_of(low));
    lh_timer_deinit(lh_addr_of(high));
    lh_timer_group_deinit(lh_addr_of(group));
}

lh_void
timer_group_fires_higher_priority_first_when_due(lh_test_t *test)
{
    lh_timer_group_t group = {0};
    lh_timer_t a = {0};
    lh_timer_t b = {0};
    lh_timer_t c = {0};
    fire_log_t log = {0};

    lh_timer_group_init(lh_addr_of(group));
    lh_timer_init(lh_addr_of(a));
    lh_timer_init(lh_addr_of(b));
    lh_timer_init(lh_addr_of(c));

    /* Insert low, then mid, then high — list must reorder by priority. */
    lh_timer_start(lh_addr_of(group), lh_addr_of(a), 10, lh_bool_true, 1, on_fire, lh_addr_of(log),
                   0);
    lh_timer_start(lh_addr_of(group), lh_addr_of(b), 10, lh_bool_true, 3, on_fire, lh_addr_of(log),
                   0);
    lh_timer_start(lh_addr_of(group), lh_addr_of(c), 10, lh_bool_true, 5, on_fire, lh_addr_of(log),
                   0);

    lh_test_check_eq(test, lh_timer_group_until_next(lh_addr_of(group), 0), 10U);
    lh_timer_group_handler(lh_addr_of(group), 10);
    lh_test_require_eq(test, log.count, 3);
    lh_test_check_eq(test, log.order[0], 5);
    lh_test_check_eq(test, log.order[1], 3);
    lh_test_check_eq(test, log.order[2], 1);

    lh_timer_deinit(lh_addr_of(a));
    lh_timer_deinit(lh_addr_of(b));
    lh_timer_deinit(lh_addr_of(c));
    lh_timer_group_deinit(lh_addr_of(group));
}

lh_void
timer_group_one_shot_stops_after_fire(lh_test_t *test)
{
    lh_timer_group_t group = {0};
    lh_timer_t once = {0};
    fire_log_t log = {0};

    lh_timer_group_init(lh_addr_of(group));
    lh_timer_init(lh_addr_of(once));
    lh_timer_start(lh_addr_of(group), lh_addr_of(once), 5, lh_bool_false, 0, on_fire,
                   lh_addr_of(log), 0);

    lh_timer_group_handler(lh_addr_of(group), 5);
    lh_test_check_eq(test, log.count, 1);
    lh_test_check_eq(test, lh_timer_is_running(lh_addr_of(once)), lh_bool_false);

    lh_timer_group_handler(lh_addr_of(group), 10);
    lh_test_check_eq(test, log.count, 1);

    lh_timer_deinit(lh_addr_of(once));
    lh_timer_group_deinit(lh_addr_of(group));
}

lh_void
timer_group_pause_skips_due(lh_test_t *test)
{
    lh_timer_group_t group = {0};
    lh_timer_t t = {0};
    fire_log_t log = {0};

    lh_timer_group_init(lh_addr_of(group));
    lh_timer_init(lh_addr_of(t));
    lh_timer_start(lh_addr_of(group), lh_addr_of(t), 5, lh_bool_true, 0, on_fire, lh_addr_of(log),
                   0);
    lh_timer_pause(lh_addr_of(t));
    lh_test_check_eq(test, lh_timer_is_running(lh_addr_of(t)), lh_bool_true);

    lh_timer_group_handler(lh_addr_of(group), 5);
    lh_test_check_eq(test, log.count, 0);

    lh_timer_resume(lh_addr_of(t), 5);
    lh_timer_group_handler(lh_addr_of(group), 10);
    lh_test_check_eq(test, log.count, 1);

    lh_timer_deinit(lh_addr_of(t));
    lh_timer_group_deinit(lh_addr_of(group));
}

lh_void
timer_set_priority_relinks_while_running(lh_test_t *test)
{
    lh_timer_group_t group = {0};
    lh_timer_t low = {0};
    lh_timer_t high = {0};
    fire_log_t log = {0};

    lh_timer_group_init(lh_addr_of(group));
    lh_timer_init(lh_addr_of(low));
    lh_timer_init(lh_addr_of(high));
    lh_timer_start(lh_addr_of(group), lh_addr_of(low), 10, lh_bool_true, 1, on_fire,
                   lh_addr_of(log), 0);
    lh_timer_start(lh_addr_of(group), lh_addr_of(high), 10, lh_bool_true, 2, on_fire,
                   lh_addr_of(log), 0);

    lh_timer_group_set_priority(lh_addr_of(group), lh_addr_of(low), 9);
    lh_test_check_eq(test, lh_timer_get_priority(lh_addr_of(low)), 9);

    lh_timer_group_handler(lh_addr_of(group), 10);
    lh_test_require_eq(test, log.count, 2);
    lh_test_check_eq(test, log.order[0], 9);
    lh_test_check_eq(test, log.order[1], 2);

    lh_timer_deinit(lh_addr_of(low));
    lh_timer_deinit(lh_addr_of(high));
    lh_timer_group_deinit(lh_addr_of(group));
}

lh_void
timer_group_start_after_waits_its_delay_then_its_period(lh_test_t *test)
{
    lh_timer_group_t group = {0};
    lh_timer_t timer = {0};
    fire_log_t log = {0};

    lh_timer_group_init(lh_addr_of(group));
    lh_timer_init(lh_addr_of(timer));
    lh_timer_start_after(lh_addr_of(group), lh_addr_of(timer), 3, 10, lh_bool_true, 0, on_fire,
                         lh_addr_of(log), 100);
    lh_timer_group_handler(lh_addr_of(group), 102);
    lh_test_check_eq(test, log.count, 0);
    lh_timer_group_handler(lh_addr_of(group), 103);
    lh_test_check_eq(test, log.count, 1);
    lh_timer_group_handler(lh_addr_of(group), 112);
    lh_test_check_eq(test, log.count, 1);
    lh_timer_group_handler(lh_addr_of(group), 113);
    lh_test_check_eq(test, log.count, 2);
    lh_timer_deinit(lh_addr_of(timer));
    lh_timer_group_deinit(lh_addr_of(group));
}

lh_void
timer_group_a_zero_delay_fires_at_the_next_handler_once(lh_test_t *test)
{
    lh_timer_group_t group = {0};
    lh_timer_t timer = {0};
    fire_log_t log = {0};

    lh_timer_group_init(lh_addr_of(group));
    lh_timer_init(lh_addr_of(timer));
    lh_timer_start_after(lh_addr_of(group), lh_addr_of(timer), 0, 0, lh_bool_false, 0, on_fire,
                         lh_addr_of(log), 50);
    lh_timer_group_handler(lh_addr_of(group), 50);
    lh_timer_group_handler(lh_addr_of(group), 60);
    lh_test_check_eq(test, log.count, 1);
    lh_test_check(test, !lh_timer_is_running(lh_addr_of(timer)));
    lh_timer_group_deinit(lh_addr_of(group));
}

lh_void
timer_group_keeps_its_phase_and_skips_missed_periods(lh_test_t *test)
{
    lh_timer_group_t group = {0};
    lh_timer_t timer = {0};
    fire_log_t log = {0};

    lh_timer_group_init(lh_addr_of(group));
    lh_timer_init(lh_addr_of(timer));
    lh_timer_start(lh_addr_of(group), lh_addr_of(timer), 10, lh_bool_true, 0, on_fire,
                   lh_addr_of(log), 0);
    /* A late frame keeps the phase: the next fire is at 20, not 13 + 10. */
    lh_timer_group_handler(lh_addr_of(group), 13);
    lh_test_check_eq(test, lh_timer_get_last(lh_addr_of(timer)), 10U);
    /* Three periods missed: one call, then a fresh start from now. */
    lh_timer_group_handler(lh_addr_of(group), 47);
    lh_test_check_eq(test, log.count, 2);
    lh_test_check_eq(test, lh_timer_get_last(lh_addr_of(timer)), 47U);
    lh_timer_deinit(lh_addr_of(timer));
    lh_timer_group_deinit(lh_addr_of(group));
}

/* Stops the other timer from inside its own callback. */
struct stopper
{
    lh_timer_t *other;
    int calls;
};

typedef struct stopper stopper_t;

lh_void
on_stop_other(lh_timer_t * /*self*/, lh_ptr context)
{
    stopper_t *s = (stopper_t *)context;

    ++s->calls;
    lh_timer_stop(s->other);
}

lh_void
timer_group_a_callback_may_stop_the_next_timer(lh_test_t *test)
{
    lh_timer_group_t group = {0};
    lh_timer_t first = {0};
    lh_timer_t second = {0};
    fire_log_t log = {0};
    stopper_t s = {&second, 0};

    lh_timer_group_init(lh_addr_of(group));
    lh_timer_init(lh_addr_of(first));
    lh_timer_init(lh_addr_of(second));
    lh_timer_start(lh_addr_of(group), lh_addr_of(first), 5, lh_bool_true, 9, on_stop_other,
                   lh_addr_of(s), 0);
    lh_timer_start(lh_addr_of(group), lh_addr_of(second), 5, lh_bool_true, 1, on_fire,
                   lh_addr_of(log), 0);
    lh_timer_group_handler(lh_addr_of(group), 5);
    lh_test_check_eq(test, s.calls, 1);
    lh_test_check_eq(test, log.count, 0);
    lh_timer_deinit(lh_addr_of(first));
    lh_timer_deinit(lh_addr_of(second));
    lh_timer_group_deinit(lh_addr_of(group));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(timer_priority, compare_suite),
    lh_test_entry_of(timer_group, fires_higher_priority_first_when_due),
    lh_test_entry_of(timer_group, one_shot_stops_after_fire),
    lh_test_entry_of(timer_group, pause_skips_due),
    lh_test_entry_of(timer_set_priority, relinks_while_running),
    lh_test_entry_of(timer_group, start_after_waits_its_delay_then_its_period),
    lh_test_entry_of(timer_group, a_zero_delay_fires_at_the_next_handler_once),
    lh_test_entry_of(timer_group, keeps_its_phase_and_skips_missed_periods),
    lh_test_entry_of(timer_group, a_callback_may_stop_the_next_timer),
};

const lh_test_list_t lh_core_timer_tests = lh_test_list_initializer(entries);
