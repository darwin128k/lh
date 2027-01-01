#include <lh/core/net/modbus/schedule.h>
#include <lh/test/check.h>
#include <lh/test/items.h>
#include <lh/test/list.h>

/* -- The schedule: what is due, and when -------------------------------------------
   Three requests over five wants, as lh_mb_plan_reads makes them: wants 0-1 (a
   temperature at 1 s, a setting at 60 s), want 2 alone, wants 3-4. */

static const lh_mb_want_t k_wants[] = {{10, 1}, {11, 1}, {100, 1}, {200, 2}, {203, 1}};
static const lh_u64_t k_start = 1000000U;

struct scheduled
{
    lh_mb_schedule_t schedule;
    /* What the last run() asked for, in order. */
    lh_u16_t sent[5];
    lh_u16_t sent_count;
};

typedef struct scheduled scheduled_t;

/* Attempt everything due at @p now, in the schedule's order. */

lh_void
scheduled_run(scheduled_t *self, lh_u64_t now)
{
    self->sent_count = 0;
    for (lh_u16_t i; (i = lh_mb_schedule_find_due(&self->schedule, now)) <
                     lh_mb_schedule_get_count(&self->schedule);)
    {
        self->sent[self->sent_count++] = i;
        lh_mb_schedule_mark_done(&self->schedule, i, now);
    }
}

lh_void
scheduled_init(lh_test_t *test, scheduled_t *self)
{
    const scheduled_t zero = {0};

    *self = zero;

    lh_mb_read_t reads[5];
    const lh_u16_t count = lh_mb_plan_reads(k_wants, 5, reads, 5);
    lh_mb_schedule_init(&self->schedule);
    lh_test_check(test, lh_mb_schedule_try_assign(&self->schedule, reads, count, 5, k_start));
    lh_mb_schedule_set_want_period_us(&self->schedule, 0, 1000000U);
    lh_mb_schedule_set_want_period_us(&self->schedule, 1, 60000000U);
    lh_mb_schedule_set_want_period_us(&self->schedule, 2, 5000000U);
    lh_mb_schedule_set_want_period_us(&self->schedule, 3, 30000000U);
    lh_mb_schedule_set_want_period_us(&self->schedule, 4, 0U); /* keeps the default */
}

lh_void
scheduled_deinit(scheduled_t *self)
{
    lh_mb_schedule_deinit(&self->schedule);
}

lh_void
lh_mb_schedule_a_request_is_polled_at_the_shortest_period_of_its_wants(lh_test_t *test)
{
    scheduled_t s;

    scheduled_init(test, &s);

    lh_test_require_eq(test, lh_mb_schedule_get_count(&s.schedule), 3);
    /* The 60 s setting rides with the 1 s temperature. */
    lh_test_check_eq(test, lh_mb_schedule_get_read_period_us(&s.schedule, 0), 1000000U);
    lh_test_check_eq(test, lh_mb_schedule_get_read_period_us(&s.schedule, 1), 5000000U);
    /* 30 s and the 10 s default: 10 s. */
    lh_test_check_eq(test, lh_mb_schedule_get_read_period_us(&s.schedule, 2),
                     LH_MB_SCHEDULE_PERIOD_US);
    scheduled_deinit(&s);
}

lh_void
lh_mb_schedule_everything_is_due_at_the_start_and_then_at_its_period(lh_test_t *test)
{
    scheduled_t s;

    scheduled_init(test, &s);

    scheduled_run(&s, k_start);
    lh_test_check_eq(test, s.sent_count, 3U);
    scheduled_run(&s, k_start + 999999U);
    lh_test_check_eq(test, s.sent_count, 0U);
    scheduled_run(&s, k_start + 1000000U);
    lh_test_check_items_eq(test, s.sent, s.sent_count, lh_u16_t, 0);
    lh_test_check_eq(test, lh_mb_schedule_get_next_due_us(&s.schedule), k_start + 2000000U);
    scheduled_run(&s, k_start + 5000000U);
    lh_test_check_items_eq(
        test, s.sent, s.sent_count, lh_u16_t, 0,
        1); /* the most overdue first: request 0 has waited since +2 s, request 1 since +5 s */
    scheduled_deinit(&s);
}

lh_void
lh_mb_schedule_ten_seconds_of_polling_ask_each_request_as_often_as_it_needs(lh_test_t *test)
{
    scheduled_t s;

    scheduled_init(test, &s);
    int asked[3] = {0, 0, 0};

    for (lh_u64_t t = k_start; t < k_start + 10000000U; t += 100000U)
    {
        scheduled_run(&s, t);
        for (lh_u16_t i = 0; i < s.sent_count; ++i)
        {
            ++asked[s.sent[i]];
        }
    }
    /* Every second. */
    lh_test_check_eq(test, asked[0], 10);
    /* Every five seconds. */
    lh_test_check_eq(test, asked[1], 2);
    /* Once in ten seconds. */
    lh_test_check_eq(test, asked[2], 1);
    scheduled_deinit(&s);
}

lh_void
lh_mb_schedule_a_watched_want_is_fresh_at_once_and_then_fast(lh_test_t *test)
{
    scheduled_t s;

    scheduled_init(test, &s);

    scheduled_run(&s, k_start);
    lh_mb_schedule_watch(&s.schedule, 3, k_start + 100000U);
    scheduled_run(&s, k_start + 100000U);
    lh_test_check_items_eq(test, s.sent, s.sent_count, lh_u16_t, 2); /* due at once, not in 10 s */
    lh_test_check_eq(test, lh_mb_schedule_get_read_period_us(&s.schedule, 2),
                     LH_MB_SCHEDULE_FAST_US);
    scheduled_run(&s, k_start + 100000U + LH_MB_SCHEDULE_FAST_US);
    lh_test_check_items_eq(test, s.sent, s.sent_count, lh_u16_t, 2);
    scheduled_deinit(&s);
}

lh_void
lh_mb_schedule_watches_are_counted_and_the_last_unwatch_slows_it_down(lh_test_t *test)
{
    scheduled_t s;

    scheduled_init(test, &s);

    lh_mb_schedule_watch(&s.schedule, 2, k_start);
    lh_mb_schedule_watch(&s.schedule, 2, k_start);
    lh_mb_schedule_unwatch(&s.schedule, 2);
    /* Another screen still shows it. */
    lh_test_check_eq(test, lh_mb_schedule_get_want_period_us(&s.schedule, 2),
                     LH_MB_SCHEDULE_FAST_US);
    lh_mb_schedule_unwatch(&s.schedule, 2);
    lh_test_check_eq(test, lh_mb_schedule_get_want_period_us(&s.schedule, 2), 5000000U);
    lh_mb_schedule_unwatch(&s.schedule, 2);
    /* Not below zero. */
    lh_test_check_eq(test, lh_mb_schedule_get_want_period_us(&s.schedule, 2), 5000000U);
    scheduled_deinit(&s);
}

lh_void
lh_mb_schedule_a_watch_does_not_slow_a_want_that_is_faster_already(lh_test_t *test)
{
    scheduled_t s;

    scheduled_init(test, &s);

    lh_mb_schedule_set_fast(&s.schedule, 2000000U);
    lh_mb_schedule_watch(&s.schedule, 0, k_start);
    lh_test_check_eq(test, lh_mb_schedule_get_want_period_us(&s.schedule, 0), 1000000U);
    scheduled_deinit(&s);
}

lh_void
lh_mb_schedule_a_dead_device_is_asked_at_the_period_and_not_as_fast_as_possible(lh_test_t *test)
{
    scheduled_t s;

    scheduled_init(test, &s);
    int attempts = 0;

    /* Every attempt fails; the master marks it done all the same. */
    for (lh_u64_t t = k_start; t < k_start + 3000000U; t += 1000U)
    {
        scheduled_run(&s, t);
        for (lh_u16_t i = 0; i < s.sent_count; ++i)
        {
            attempts += s.sent[i] == 0 ? 1 : 0;
        }
    }
    /* Three seconds, three attempts of the 1 s request. */
    lh_test_check_eq(test, attempts, 3);
    scheduled_deinit(&s);
}

lh_void
lh_mb_schedule_finds_the_request_that_carries_a_want(lh_test_t *test)
{
    scheduled_t s;

    scheduled_init(test, &s);

    lh_test_check_eq(test, lh_mb_schedule_find_read(&s.schedule, 0), 0);
    lh_test_check_eq(test, lh_mb_schedule_find_read(&s.schedule, 1), 0);
    lh_test_check_eq(test, lh_mb_schedule_find_read(&s.schedule, 2), 1);
    lh_test_check_eq(test, lh_mb_schedule_find_read(&s.schedule, 4), 2);
    /* No such want. */
    lh_test_check_eq(test, lh_mb_schedule_find_read(&s.schedule, 5), 3);
    scheduled_deinit(&s);
}

lh_void
lh_mb_schedule_an_overloaded_line_stretches_every_period_alike(lh_test_t *test)
{
    scheduled_t s;

    scheduled_init(test, &s);

    scheduled_run(&s, k_start);
    /* 6 s later nothing has been asked: request 0 (1 s) is 5 periods late, request 1
       (5 s) is 0.2 of a period late, request 2 (10 s) is not due. By absolute lateness
       request 0 and 1 tie at nothing useful; by lateness for the period, request 0 is
       far more behind and goes first. */
    lh_test_check_eq(test, lh_mb_schedule_find_due(&s.schedule, k_start + 6000000U), 0);
    lh_test_check_eq(test, lh_mb_schedule_get_lateness(&s.schedule, 0, k_start + 6000000U),
                     5U * 1024U);
    lh_test_check_eq(test, lh_mb_schedule_get_lateness(&s.schedule, 1, k_start + 6000000U),
                     1024U / 5U);
    lh_test_check_eq(test, lh_mb_schedule_get_lateness(&s.schedule, 2, k_start + 6000000U), 0U);
    scheduled_deinit(&s);
}

lh_void
lh_mb_schedule_a_slow_request_long_overdue_does_not_starve_a_fast_one(lh_test_t *test)
{
    scheduled_t s;

    scheduled_init(test, &s);

    scheduled_run(&s, k_start);
    /* Request 2 (10 s) is 12 s late, request 0 (1 s) is 2 s late: the slow one is
       later in seconds, the fast one is later for what it is -- 2 periods against 1.2. */
    lh_mb_schedule_mark_done(&s.schedule, 0, k_start + 19000000U); /* due at +20 s */
    lh_mb_schedule_mark_done(&s.schedule, 1, k_start + 30000000U); /* not due */
    lh_test_check_eq(test, lh_mb_schedule_find_due(&s.schedule, k_start + 22000000U), 0);
    scheduled_deinit(&s);
}

lh_void
lh_mb_schedule_what_is_on_a_screen_goes_before_what_is_later(lh_test_t *test)
{
    scheduled_t s;

    scheduled_init(test, &s);

    scheduled_run(&s, k_start);
    lh_mb_schedule_watch(&s.schedule, 3, k_start + 5000000U); /* request 2, due at once */
    lh_test_check(test, lh_mb_schedule_is_read_watched(&s.schedule, 2));
    lh_test_check(test, !lh_mb_schedule_is_read_watched(&s.schedule, 0));
    /* Request 0 is four periods late; the watched one goes first all the same. */
    lh_test_check_eq(test, lh_mb_schedule_find_due(&s.schedule, k_start + 5000000U), 2);
    scheduled_deinit(&s);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_mb_schedule, a_request_is_polled_at_the_shortest_period_of_its_wants),
    lh_test_entry_of(lh_mb_schedule, everything_is_due_at_the_start_and_then_at_its_period),
    lh_test_entry_of(lh_mb_schedule, ten_seconds_of_polling_ask_each_request_as_often_as_it_needs),
    lh_test_entry_of(lh_mb_schedule, a_watched_want_is_fresh_at_once_and_then_fast),
    lh_test_entry_of(lh_mb_schedule, watches_are_counted_and_the_last_unwatch_slows_it_down),
    lh_test_entry_of(lh_mb_schedule, a_watch_does_not_slow_a_want_that_is_faster_already),
    lh_test_entry_of(lh_mb_schedule,
                     a_dead_device_is_asked_at_the_period_and_not_as_fast_as_possible),
    lh_test_entry_of(lh_mb_schedule, finds_the_request_that_carries_a_want),
    lh_test_entry_of(lh_mb_schedule, an_overloaded_line_stretches_every_period_alike),
    lh_test_entry_of(lh_mb_schedule, a_slow_request_long_overdue_does_not_starve_a_fast_one),
    lh_test_entry_of(lh_mb_schedule, what_is_on_a_screen_goes_before_what_is_later),
};

const lh_test_list_t lh_core_net_modbus_schedule_tests = lh_test_list_initializer(entries);
