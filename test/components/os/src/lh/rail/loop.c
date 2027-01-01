#include <lh/core/atomic/bool.h>
#include <lh/core/atomic/uint.h>
#include <lh/core/attribute/unused.h>
#include <lh/core/timer.h>
#include <lh/os/net.h>
#include <lh/os/net/socket.h>
#include <lh/os/thread.h>
#include <lh/os/tick.h>
#include <lh/os/wake.h>
#include <lh/rail/base/initializer.h>
#include <lh/rail/loop.h>
#include <lh/rail/runtime/base.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/deadline.h>

/* A period no test waits for. */
enum
{
    long_period = 60000
};

/* A loop and the number of its steps. */
struct counter
{
    lh_atomic_uint_t steps;
    /* Steps that saw that they are the last. */
    lh_atomic_uint_t last;
    lh_rail_loop_t *loop;
};

lh_void
count_step(lh_ptr user)
{
    struct counter *self = user;

    lh_atomic_uint_fetch_add_acq_rel(&self->steps, 1U);
    if (self->loop != lh_null && lh_rail_loop_is_last_step(self->loop))
    {
        lh_atomic_uint_fetch_add_acq_rel(&self->last, 1U);
    }
}

lh_bool_t
counter_init(struct counter *self, lh_u32_t period)
{
    *self = (struct counter){0};
    self->loop = lh_rail_loop_try_create(period, count_step, self);
    return self->loop != lh_null;
}

lh_uint_t
counter_get_steps(const struct counter *self)
{
    return lh_atomic_uint_get_acquire(&self->steps);
}

/* Whether `value` comes to `at_least` in time. */
lh_bool_t
wait_for_count(const lh_atomic_uint_t *value, lh_uint_t at_least)
{
    lh_test_os_deadline_t end;

    lh_test_os_deadline_init(&end, LH_TEST_OS_DEADLINE_MS);
    while (lh_atomic_uint_get_acquire(value) < at_least && lh_test_os_deadline_wait(&end))
    {
    }
    return lh_atomic_uint_get_acquire(value) >= at_least;
}

lh_void
fire(lh_timer_t *timer, lh_ptr user)
{
    (lh_void) timer;
    lh_atomic_uint_fetch_add_acq_rel(user, 1U);
}

/* Let `timer` count in `fired` every 20 ms. */
lh_void
start_timer(struct counter *counter, lh_timer_t *timer, lh_atomic_uint_t *fired)
{
    lh_timer_init(timer);
    lh_timer_start(lh_rail_loop_get_timers_mut(counter->loop), timer, 20U, lh_bool_true, 0U, fire,
                   fired, lh_os_tick_ms());
}

lh_void
rail_loop_try_create_refuses_on_a_base_without_a_signal(lh_test_t *test)
{
    lh_rail_base_t saved = lh_rail_base_empty_initializer();
    struct counter c = {0};

    lh_rail_base_assign(&saved, lh_rail_runtime_base_get());
    lh_rail_base_set_signal_wait_cb(lh_rail_runtime_base_get_mut(), lh_null);
    lh_test_check_eq(test, lh_rail_loop_try_create(10U, count_step, &c), lh_null);
    lh_rail_base_assign(lh_rail_runtime_base_get_mut(), &saved);
}

lh_void
rail_loop_try_start_refuses_on_a_base_without_threads(lh_test_t *test)
{
    lh_rail_base_t saved = lh_rail_base_empty_initializer();
    struct counter c;

    lh_test_require(test, counter_init(&c, 10U));
    lh_rail_base_assign(&saved, lh_rail_runtime_base_get());
    lh_rail_base_set_thread_start_cb(lh_rail_runtime_base_get_mut(), lh_null);
    lh_test_check(test, !lh_rail_loop_try_start(c.loop));
    lh_rail_base_assign(lh_rail_runtime_base_get_mut(), &saved);

    /* Never started: destroy only frees it. */
    lh_rail_loop_destroy(c.loop);
    lh_test_check_eq(test, counter_get_steps(&c), 0U);
}

lh_void
rail_loop_pass_runs_one_step_and_waits_up_to_the_period(lh_test_t *test)
{
    struct counter c;

    lh_test_require(test, counter_init(&c, 50U));
    const lh_u32_t next = lh_rail_loop_pass(c.loop);
    lh_test_check_eq(test, counter_get_steps(&c), 1U);
    lh_test_check_gt(test, next, 0U);
    lh_test_check_le(test, next, 50U);
    lh_test_check(test, !lh_rail_loop_is_last_step(c.loop));
    lh_rail_loop_destroy(c.loop);
    /* Never started: destroy frees it and runs no last step of its own. */
    lh_test_check_eq(test, counter_get_steps(&c), 1U);
}

lh_void
rail_loop_pass_a_due_timer_shortens_the_wait_and_fires_on_the_next_pass(lh_test_t *test)
{
    struct counter c;
    lh_atomic_uint_t fired = {0};
    lh_timer_t timer;

    lh_test_require(test, counter_init(&c, long_period));
    start_timer(&c, &timer, &fired);
    lh_test_check_le(test, lh_rail_loop_pass(c.loop), 20U);
    for (int i = 0; i < 200 && lh_atomic_uint_get_acquire(&fired) == 0U; ++i)
    {
        lh_rail_loop_sleep(c.loop, lh_rail_loop_pass(c.loop));
    }
    lh_test_check_ge(test, lh_atomic_uint_get_acquire(&fired), 1U);
    lh_rail_loop_destroy(c.loop);
}

lh_void
count_and_hint(lh_ptr user)
{
    const struct counter *self = user;

    count_step(user);
    lh_rail_loop_hint(self->loop);
}

lh_void
rail_loop_pass_a_wake_during_the_step_asks_for_the_next_pass_at_once(lh_test_t *test)
{
    struct counter c = {0};

    c.loop = lh_rail_loop_try_create(long_period, count_and_hint, &c);
    lh_test_require_ne(test, c.loop, lh_null);
    lh_test_check_eq(test, lh_rail_loop_pass(c.loop), 0U);
    lh_rail_loop_destroy(c.loop);
}

lh_void
rail_loop_pass_a_wake_before_the_pass_is_taken_by_it(lh_test_t *test)
{
    struct counter c;

    lh_test_require(test, counter_init(&c, long_period));
    lh_rail_loop_wake(c.loop);
    lh_test_check_gt(test, lh_rail_loop_pass(c.loop), 0U);
    lh_rail_loop_destroy(c.loop);
}

lh_void
rail_loop_pass_after_a_stop_the_next_pass_is_the_last(lh_test_t *test)
{
    struct counter c;

    lh_test_require(test, counter_init(&c, long_period));
    LH_ATTRIBUTE_UNUSED(lh_rail_loop_pass(c.loop));
    lh_test_check(test, !lh_rail_loop_is_last_step(c.loop));
    lh_rail_loop_ask_stop(c.loop);
    LH_ATTRIBUTE_UNUSED(lh_rail_loop_pass(c.loop));
    lh_test_check(test, lh_rail_loop_is_last_step(c.loop));
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&c.last), 1U);
    lh_rail_loop_destroy(c.loop);
    lh_test_check_eq(test, counter_get_steps(&c), 2U);
}

lh_void
rail_loop_a_wake_runs_a_step_well_before_the_period(lh_test_t *test)
{
    struct counter c;

    lh_test_require(test, counter_init(&c, long_period));
    lh_test_check(test, lh_rail_loop_try_start(c.loop));
    lh_test_check(test, wait_for_count(&c.steps, 1U));
    const lh_uint_t before = counter_get_steps(&c);
    lh_rail_loop_wake(c.loop);
    lh_test_check(test, wait_for_count(&c.steps, before + 1U));
    lh_rail_loop_destroy(c.loop);
}

lh_void
rail_loop_the_period_runs_steps_without_a_wake(lh_test_t *test)
{
    struct counter c;

    lh_test_require(test, counter_init(&c, 10U));
    lh_test_check(test, lh_rail_loop_try_start(c.loop));
    LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(120U));
    lh_test_check_ge(test, counter_get_steps(&c), 4U);
    lh_rail_loop_destroy(c.loop);
}

lh_void
rail_loop_destroy_runs_one_last_step_that_sees_the_stop(lh_test_t *test)
{
    struct counter c;

    lh_test_require(test, counter_init(&c, long_period));
    lh_test_check(test, lh_rail_loop_try_start(c.loop));
    lh_test_check(test, wait_for_count(&c.steps, 1U));
    lh_rail_loop_destroy(c.loop);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&c.last), 1U);
}

lh_void
rail_loop_a_timer_cuts_a_long_period_short(lh_test_t *test)
{
    struct counter c;
    lh_atomic_uint_t fired = {0};
    lh_timer_t timer;

    lh_test_require(test, counter_init(&c, long_period));
    start_timer(&c, &timer, &fired);
    lh_test_check(test, lh_rail_loop_try_start(c.loop));
    lh_test_check(test, wait_for_count(&fired, 3U));
    lh_rail_loop_destroy(c.loop);
}

lh_void
rail_loop_a_loop_never_started_is_just_freed(lh_test_t *test)
{
    struct counter c;

    lh_test_require(test, counter_init(&c, 10U));
    lh_rail_loop_destroy(c.loop);
    lh_test_check_eq(test, counter_get_steps(&c), 0U);
    lh_test_check_eq(test, lh_rail_loop_try_create(0U, count_step, &c), lh_null);
    lh_test_check_eq(test, lh_rail_loop_try_create(10U, lh_null, &c), lh_null);
}

lh_void
rail_loop_a_hint_also_runs_a_step(lh_test_t *test)
{
    struct counter c;

    lh_test_require(test, counter_init(&c, long_period));
    lh_test_check(test, lh_rail_loop_try_start(c.loop));
    lh_test_check(test, wait_for_count(&c.steps, 1U));
    const lh_uint_t before = counter_get_steps(&c);
    /* A missed hint waits for the period: repeat until one lands. */
    for (int i = 0; i < 200 && counter_get_steps(&c) <= before; ++i)
    {
        lh_rail_loop_hint(c.loop);
        LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(5U));
    }
    lh_test_check_gt(test, counter_get_steps(&c), before);
    lh_rail_loop_destroy(c.loop);
}

/* A waiter that sleeps in poll on a wake signal, as a loop over sockets does. */
lh_void
poll_wait(lh_ptr waiter, lh_u32_t timeout_ms)
{
    lh_os_wake_t *wake = waiter;
    lh_os_net_socket_poll_t entry;

    lh_os_wake_get_poll(wake, &entry);
    if (lh_os_net_socket_poll(&entry, 1U, timeout_ms) > 0 &&
        lh_os_net_socket_poll_is_readable(&entry))
    {
        LH_ATTRIBUTE_UNUSED(lh_os_wake_reset(wake));
    }
}

lh_void
poll_wake(lh_ptr waiter)
{
    LH_ATTRIBUTE_UNUSED(lh_os_wake_signal(waiter));
}

lh_bool_t
poll_init(lh_os_wake_t *wake)
{
    lh_os_wake_init(wake);
    return lh_os_net_init() && lh_os_wake_open(wake, LH_OS_WAKE_OPEN_TIMEOUT_MS);
}

lh_void
poll_deinit(lh_os_wake_t *wake)
{
    lh_os_wake_close(wake);
    lh_os_net_deinit();
}

lh_void
rail_loop_a_waiter_on_a_wake_signal_runs_steps_and_stops(lh_test_t *test)
{
    struct counter c = {0};
    lh_os_wake_t wake;

    lh_test_require(test, poll_init(&wake));
    c.loop =
        lh_rail_loop_try_create_waiting(long_period, count_step, &c, poll_wait, poll_wake, &wake);
    lh_test_require_ne(test, c.loop, lh_null);
    lh_test_check(test, lh_rail_loop_try_start(c.loop));
    lh_test_check(test, wait_for_count(&c.steps, 1U));
    const lh_uint_t before = counter_get_steps(&c);
    lh_rail_loop_wake(c.loop);
    lh_test_check(test, wait_for_count(&c.steps, before + 1U));
    lh_rail_loop_destroy(c.loop);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&c.last), 1U);
    poll_deinit(&wake);
    lh_test_check_eq(
        test, lh_rail_loop_try_create_waiting(10U, count_step, &c, lh_null, poll_wake, &wake),
        lh_null);
}

/* A step that can be held inside a call, as one stuck on a network share is. */
struct stuck
{
    lh_atomic_bool_t hold;
    lh_atomic_uint_t held;
    lh_atomic_uint_t steps;
    lh_atomic_uint_t released;
};

lh_void
stuck_step(lh_ptr user)
{
    struct stuck *self = user;

    lh_atomic_uint_fetch_add_acq_rel(&self->steps, 1U);
    while (lh_atomic_bool_get_acquire(&self->hold))
    {
        lh_atomic_uint_set_release(&self->held, 1U);
        LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(1U));
    }
}

lh_void
stuck_release(lh_ptr user)
{
    struct stuck *self = user;

    lh_atomic_uint_fetch_add_acq_rel(&self->released, 1U);
}

/* Start `loop` and wait until it is held inside its step. */
lh_void
start_and_hold(lh_test_t *test, struct stuck *self, lh_rail_loop_t *loop)
{
    lh_atomic_bool_set_release(&self->hold, lh_bool_true);
    lh_test_check(test, lh_rail_loop_try_start(loop));
    lh_test_check(test, wait_for_count(&self->held, 1U));
}

/* Whether the abandoned `loop` is reaped in time. */
lh_bool_t
reap(lh_rail_loop_t *loop)
{
    lh_test_os_deadline_t end;

    lh_test_os_deadline_init(&end, LH_TEST_OS_DEADLINE_MS);
    do
    {
        if (lh_rail_loop_try_reap(loop))
        {
            return lh_bool_true;
        }
    } while (lh_test_os_deadline_wait(&end));
    return lh_bool_false;
}

lh_void
rail_loop_try_stop_a_free_step_ends_within_the_timeout(lh_test_t *test)
{
    struct stuck s = {0};
    lh_rail_loop_t *loop = lh_rail_loop_try_create(long_period, stuck_step, &s);

    lh_test_require_ne(test, loop, lh_null);
    lh_test_check(test, lh_rail_loop_try_stop(loop, 0U)); /* never started: nothing to wait for */
    lh_test_check(test, lh_rail_loop_try_start(loop));
    lh_test_check(test, lh_rail_loop_try_stop(loop, 5000U));
    lh_test_check(test, lh_rail_loop_is_ended(loop));
    lh_test_check_eq(test, lh_rail_loop_load_state(loop), lh_rail_loop_state_ended);
    /* It ended first: abandoning is refused, the owner destroys as usual. */
    lh_test_check(test, !lh_rail_loop_try_abandon(loop, stuck_release, &s));
    lh_rail_loop_destroy(loop);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&s.released), 0U);
}

lh_void
rail_loop_try_stop_a_stuck_step_times_out_and_ends_when_freed(lh_test_t *test)
{
    struct stuck s = {0};
    lh_rail_loop_t *loop = lh_rail_loop_try_create(long_period, stuck_step, &s);

    lh_test_require_ne(test, loop, lh_null);
    start_and_hold(test, &s, loop);
    lh_test_check(test, !lh_rail_loop_try_stop(loop, 30U));
    lh_test_check_eq(test, lh_rail_loop_load_state(loop), lh_rail_loop_state_running);
    lh_atomic_bool_set_release(&s.hold, lh_bool_false);
    lh_test_check(test, lh_rail_loop_try_stop(loop, 5000U));
    lh_rail_loop_destroy(loop);
}

lh_void
rail_loop_try_abandon_the_thread_releases_and_the_owner_reaps(lh_test_t *test)
{
    struct stuck s = {0};
    lh_rail_loop_t *loop = lh_rail_loop_try_create(long_period, stuck_step, &s);

    lh_test_require_ne(test, loop, lh_null);
    start_and_hold(test, &s, loop);
    lh_test_check(test, !lh_rail_loop_try_stop(loop, 10U));
    lh_test_check(test, lh_rail_loop_try_abandon(loop, stuck_release, &s));
    lh_test_check_eq(test, lh_rail_loop_load_state(loop), lh_rail_loop_state_abandoned);
    lh_test_check(test, !lh_rail_loop_try_reap(loop)); /* still inside its step */
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&s.released), 0U);
    lh_atomic_bool_set_release(&s.hold, lh_bool_false);
    lh_test_check(test, reap(loop));
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&s.released), 1U);
    /* The stuck step, then the last one. */
    lh_test_check_ge(test, lh_atomic_uint_get_acquire(&s.steps), 2U);
}

lh_void
rail_loop_try_abandon_works_for_a_loop_with_a_waiter(lh_test_t *test)
{
    struct stuck s = {0};
    lh_os_wake_t wake;

    lh_test_require(test, poll_init(&wake));
    lh_rail_loop_t *loop =
        lh_rail_loop_try_create_waiting(long_period, stuck_step, &s, poll_wait, poll_wake, &wake);
    lh_test_require_ne(test, loop, lh_null);
    start_and_hold(test, &s, loop);
    lh_test_check(test, !lh_rail_loop_try_stop(loop, 10U));
    lh_test_check(test, lh_rail_loop_try_abandon(loop, stuck_release, &s));
    lh_atomic_bool_set_release(&s.hold, lh_bool_false);
    lh_test_check(test, reap(loop));
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&s.released), 1U);
    poll_deinit(&wake);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(rail_loop_try_create, refuses_on_a_base_without_a_signal),
    lh_test_entry_of(rail_loop_try_start, refuses_on_a_base_without_threads),
    lh_test_entry_of(rail_loop_pass, runs_one_step_and_waits_up_to_the_period),
    lh_test_entry_of(rail_loop_pass, a_due_timer_shortens_the_wait_and_fires_on_the_next_pass),
    lh_test_entry_of(rail_loop_pass, a_wake_during_the_step_asks_for_the_next_pass_at_once),
    lh_test_entry_of(rail_loop_pass, a_wake_before_the_pass_is_taken_by_it),
    lh_test_entry_of(rail_loop_pass, after_a_stop_the_next_pass_is_the_last),
    lh_test_entry_of(rail_loop, a_wake_runs_a_step_well_before_the_period),
    lh_test_entry_of(rail_loop, the_period_runs_steps_without_a_wake),
    lh_test_entry_of(rail_loop, destroy_runs_one_last_step_that_sees_the_stop),
    lh_test_entry_of(rail_loop, a_timer_cuts_a_long_period_short),
    lh_test_entry_of(rail_loop, a_loop_never_started_is_just_freed),
    lh_test_entry_of(rail_loop, a_hint_also_runs_a_step),
    lh_test_entry_of(rail_loop, a_waiter_on_a_wake_signal_runs_steps_and_stops),
    lh_test_entry_of(rail_loop_try_stop, a_free_step_ends_within_the_timeout),
    lh_test_entry_of(rail_loop_try_stop, a_stuck_step_times_out_and_ends_when_freed),
    lh_test_entry_of(rail_loop_try_abandon, the_thread_releases_and_the_owner_reaps),
    lh_test_entry_of(rail_loop_try_abandon, works_for_a_loop_with_a_waiter),
};

const lh_test_list_t lh_rail_loop_tests = lh_test_list_initializer(entries);
