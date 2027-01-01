#include <lh/core/timer.h>
#include <lh/rail/bare.h>
#include <lh/rail/base/initializer.h>
#include <lh/rail/base/wait/forever.h>
#include <lh/rail/loop.h>
#include <lh/rail/runtime/base.h>
#include <lh/rail/system/sim/cpu.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* The board's 1 ms timer interrupt, in the CPU model: every wait for an
   interrupt is one millisecond. */
lh_void
timer_interrupt(lh_ptr user)
{
    (lh_void) user;
    lh_rail_bare_tick();
}

/* Runs a test on the base without an OS: the model ticks, the rail slot holds
   the bare base; both are put back afterwards. */
struct rail_bare
{
    lh_rail_base_t saved;
};

typedef struct rail_bare rail_bare_t;

lh_void
rail_bare_init(rail_bare_t *self)
{
    const rail_bare_t zero = {0};

    *self = zero;
    self->saved = (lh_rail_base_t)lh_rail_base_empty_initializer();
    lh_rail_base_assign(&self->saved, lh_rail_runtime_base_get());
    lh_rail_base_assign(lh_rail_runtime_base_get_mut(), lh_rail_bare_get());
    lh_rail_system_sim_cpu_set_interrupt(timer_interrupt, lh_null);
}

lh_void
rail_bare_deinit(rail_bare_t *self)
{
    lh_rail_system_sim_cpu_set_interrupt(lh_null, lh_null);
    lh_rail_base_assign(lh_rail_runtime_base_get_mut(), &self->saved);
}

lh_void
rail_bare_has_clock_lock_and_signal_but_no_threads(lh_test_t *test)
{
    rail_bare_t self;

    rail_bare_init(&self);
    lh_test_check(test, lh_rail_base_has_clock(lh_rail_bare_get()));
    lh_test_check(test, lh_rail_base_has_lock(lh_rail_bare_get()));
    lh_test_check(test, lh_rail_base_has_signal(lh_rail_bare_get()));
    lh_test_check(test, !lh_rail_base_has_thread(lh_rail_bare_get()));
    rail_bare_deinit(&self);
}

lh_void
rail_bare_a_tick_is_one_millisecond(lh_test_t *test)
{
    rail_bare_t self;

    rail_bare_init(&self);
    const lh_u64_t start = lh_rail_bare_now_ms();
    lh_rail_bare_tick();
    lh_rail_bare_tick();
    lh_test_check_eq(test, lh_rail_bare_now_ms() - start, 2u);
    rail_bare_deinit(&self);
}

lh_void
rail_bare_sections_nest_and_restore_the_mask_they_found(lh_test_t *test)
{
    rail_bare_t self;

    rail_bare_init(&self);
    lh_test_require(test, !lh_rail_system_sim_cpu_is_masked());
    const lh_usize_t outer = lh_rail_bare_critical_enter();
    lh_test_check(test, lh_rail_system_sim_cpu_is_masked());
    const lh_usize_t inner = lh_rail_bare_critical_enter();
    lh_rail_bare_critical_leave(inner);
    lh_test_check(test, lh_rail_system_sim_cpu_is_masked());
    lh_rail_bare_critical_leave(outer);
    lh_test_check(test, !lh_rail_system_sim_cpu_is_masked());
    lh_test_check(test, !lh_critical_is_empty(lh_rail_bare_critical_get()));
    rail_bare_deinit(&self);
}

lh_void
rail_bare_a_lock_masks_while_held(lh_test_t *test)
{
    rail_bare_t self;

    rail_bare_init(&self);
    lh_ptr lock = lh_rail_bare_lock_open();
    lh_test_require_ne(test, lock, lh_null);
    lh_test_check(test, lh_rail_bare_lock(lock));
    lh_test_check(test, lh_rail_system_sim_cpu_is_masked());
    lh_test_check(test, lh_rail_bare_unlock(lock));
    lh_test_check(test, !lh_rail_system_sim_cpu_is_masked());
    lh_test_check(test, lh_rail_bare_lock_close(lock));
    rail_bare_deinit(&self);
}

lh_void
rail_bare_a_wait_without_a_wake_lasts_its_timeout(lh_test_t *test)
{
    rail_bare_t self;

    rail_bare_init(&self);
    lh_ptr lock = lh_rail_bare_lock_open();
    lh_ptr signal = lh_rail_bare_signal_open();
    lh_test_require_ne(test, lock, lh_null);
    lh_test_require_ne(test, signal, lh_null);
    lh_test_require(test, lh_rail_bare_lock(lock));
    const lh_u64_t start = lh_rail_bare_now_ms();
    lh_test_check(test, lh_rail_bare_signal_wait(signal, lock, 15u));
    lh_test_check_eq(test, lh_rail_bare_now_ms() - start, 15u);
    lh_test_check(test, lh_rail_system_sim_cpu_is_masked());
    lh_test_require(test, lh_rail_bare_unlock(lock));
    lh_test_check(test, lh_rail_bare_signal_close(signal));
    lh_test_check(test, lh_rail_bare_lock_close(lock));
    rail_bare_deinit(&self);
}

/* An interrupt handler that raises the signal on its third tick. */
struct raiser
{
    lh_ptr signal;
    int ticks;
};

typedef struct raiser raiser_t;

lh_void
raiser_init(raiser_t *self)
{
    const raiser_t zero = {0};

    *self = zero;
}

lh_void
raise_on_third_tick(lh_ptr user)
{
    raiser_t *r = (raiser_t *)user;
    lh_rail_bare_tick();
    if (++r->ticks == 3)
    {
        lh_rail_bare_signal_wake(r->signal);
    }
}

lh_void
rail_bare_a_wake_from_an_interrupt_ends_the_wait(lh_test_t *test)
{
    rail_bare_t self;

    rail_bare_init(&self);
    lh_ptr lock = lh_rail_bare_lock_open();
    raiser_t r;

    raiser_init(&r);
    r.signal = lh_rail_bare_signal_open();
    lh_rail_system_sim_cpu_set_interrupt(raise_on_third_tick, &r);
    lh_test_require(test, lh_rail_bare_lock(lock));
    const lh_u64_t start = lh_rail_bare_now_ms();
    lh_test_check(test, lh_rail_bare_signal_wait(r.signal, lock, lh_rail_base_wait_forever));
    lh_test_check_eq(test, lh_rail_bare_now_ms() - start, 3u);
    lh_test_require(test, lh_rail_bare_unlock(lock));
    /* The wake was consumed: a second wait lasts its timeout. */
    lh_test_require(test, lh_rail_bare_lock(lock));
    lh_test_check(test, lh_rail_bare_signal_wait(r.signal, lock, 5u));
    lh_test_check_ge(test, lh_rail_bare_now_ms() - start, 8u);
    lh_test_require(test, lh_rail_bare_unlock(lock));
    lh_rail_bare_signal_close(r.signal);
    lh_rail_bare_lock_close(lock);
    rail_bare_deinit(&self);
}

lh_void
rail_bare_a_wake_before_the_wait_ends_it_at_once(lh_test_t *test)
{
    rail_bare_t self;

    rail_bare_init(&self);
    lh_ptr lock = lh_rail_bare_lock_open();
    lh_ptr signal = lh_rail_bare_signal_open();
    lh_rail_bare_signal_wake(signal);
    lh_test_require(test, lh_rail_bare_lock(lock));
    const lh_u64_t start = lh_rail_bare_now_ms();
    lh_test_check(test, lh_rail_bare_signal_wait(signal, lock, 1000u));
    lh_test_check_eq(test, lh_rail_bare_now_ms(), start);
    lh_test_require(test, lh_rail_bare_unlock(lock));
    lh_rail_bare_signal_close(signal);
    lh_rail_bare_lock_close(lock);
    rail_bare_deinit(&self);
}

/* A loop driven from "main" by passes, on the base without an OS. */
struct board
{
    lh_rail_loop_t *loop;
    int steps;
    int fired;
};

typedef struct board board_t;

lh_void
board_init(board_t *self)
{
    const board_t zero = {0};

    *self = zero;
}

lh_void
board_step(lh_ptr user)
{
    board_t *b = (board_t *)user;
    ++b->steps;
    if (b->fired > 0 && !lh_rail_loop_is_last_step(b->loop))
    {
        lh_rail_loop_ask_stop(b->loop);
    }
}

lh_void
board_timer(lh_timer_t *unused, lh_ptr user)
{
    (lh_void) unused;
    ++((board_t *)user)->fired;
}

lh_void
rail_bare_a_loop_runs_by_passes_without_a_thread(lh_test_t *test)
{
    rail_bare_t self;

    rail_bare_init(&self);
    board_t b;

    board_init(&b);
    b.loop = lh_rail_loop_try_create(10U, board_step, &b);
    lh_test_require_ne(test, b.loop, lh_null);
    lh_test_check(test, !lh_rail_loop_try_start(b.loop));

    lh_timer_t timer;
    lh_timer_init(&timer);
    const lh_u64_t start = lh_rail_bare_now_ms();
    lh_timer_start(lh_rail_loop_get_timers_mut(b.loop), &timer, 25U, lh_bool_false, 0U, board_timer,
                   &b, (lh_tick_t)start);

    for (int guard = 0; guard < 1000 && !lh_rail_loop_is_last_step(b.loop); ++guard)
    {
        lh_rail_loop_sleep(b.loop, lh_rail_loop_pass(b.loop));
    }

    lh_test_check(test, lh_rail_loop_is_last_step(b.loop));
    lh_test_check_eq(test, b.fired, 1);
    const lh_u64_t elapsed = lh_rail_bare_now_ms() - start;
    lh_test_check_ge(test, elapsed, 25u);
    lh_test_check_lt(test, elapsed, 40u);
    /* Steps at 0, 10, 20, 25 (the timer), then the last one. */
    lh_test_check_ge(test, b.steps, 4);
    lh_test_check_le(test, b.steps, 6);
    lh_rail_loop_destroy(b.loop);
    rail_bare_deinit(&self);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(rail_bare, has_clock_lock_and_signal_but_no_threads),
    lh_test_entry_of(rail_bare, a_tick_is_one_millisecond),
    lh_test_entry_of(rail_bare, sections_nest_and_restore_the_mask_they_found),
    lh_test_entry_of(rail_bare, a_lock_masks_while_held),
    lh_test_entry_of(rail_bare, a_wait_without_a_wake_lasts_its_timeout),
    lh_test_entry_of(rail_bare, a_wake_from_an_interrupt_ends_the_wait),
    lh_test_entry_of(rail_bare, a_wake_before_the_wait_ends_it_at_once),
    lh_test_entry_of(rail_bare, a_loop_runs_by_passes_without_a_thread),
};

const lh_test_list_t lh_rail_bare_tests = lh_test_list_initializer(entries);
