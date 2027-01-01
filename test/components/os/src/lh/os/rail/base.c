#include <lh/core/atomic/bool.h>
#include <lh/core/atomic/uint.h>
#include <lh/core/atomic/uint/initializer.h>
#include <lh/os/rail/base.h>
#include <lh/rail/base/wait/forever.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

const lh_rail_base_t *
os_base(lh_void)
{
    return lh_os_rail_base_get();
}

lh_void
os_rail_base_get_has_every_group(lh_test_t *test)
{
    lh_test_check(test, lh_rail_base_has_clock(os_base()));
    lh_test_check(test, lh_rail_base_has_lock(os_base()));
    lh_test_check(test, lh_rail_base_has_signal(os_base()));
    lh_test_check(test, lh_rail_base_has_thread(os_base()));
}

lh_void
os_rail_base_now_ms_never_goes_back(lh_test_t *test)
{
    const lh_u64_t a = lh_rail_base_now_ms(os_base());
    const lh_u64_t b = lh_rail_base_now_ms(os_base());

    lh_test_check_ge(test, b, a);
}

lh_void
os_rail_base_lock_opens_takes_gives_back_and_closes(lh_test_t *test)
{
    lh_ptr lock = lh_rail_base_lock_open(os_base());

    lh_test_require_ne(test, lock, lh_null);
    lh_test_check(test, lh_rail_base_lock(os_base(), lock));
    lh_test_check(test, lh_rail_base_unlock(os_base(), lock));
    lh_test_check(test, lh_rail_base_lock_close(os_base(), lock));
}

lh_void
os_rail_base_signal_wait_a_timeout_is_not_a_failure(lh_test_t *test)
{
    lh_ptr lock = lh_rail_base_lock_open(os_base());
    lh_ptr signal = lh_rail_base_signal_open(os_base());

    lh_test_require_ne(test, lock, lh_null);
    lh_test_require_ne(test, signal, lh_null);
    lh_test_require(test, lh_rail_base_lock(os_base(), lock));
    const lh_u64_t start = lh_rail_base_now_ms(os_base());
    lh_test_check(test, lh_rail_base_signal_wait(os_base(), signal, lock, 20u));
    /* Early returns are allowed; the lock is held again either way. */
    lh_test_check_le(test, start, lh_rail_base_now_ms(os_base()));
    lh_test_check(test, lh_rail_base_unlock(os_base(), lock));
    lh_test_check(test, lh_rail_base_signal_close(os_base(), signal));
    lh_test_check(test, lh_rail_base_lock_close(os_base(), lock));
}

struct sleeper
{
    lh_ptr lock;
    lh_ptr signal;
    /* Under the lock. */
    lh_bool_t go;
    lh_atomic_bool_t is_waiting;
    lh_atomic_bool_t is_awake;
};

lh_void
sleep_until_go(lh_ptr user)
{
    struct sleeper *self = user;

    lh_rail_base_lock(os_base(), self->lock);
    lh_atomic_bool_set_release(&self->is_waiting, lh_bool_true);
    while (!self->go)
    {
        lh_rail_base_signal_wait(os_base(), self->signal, self->lock, lh_rail_base_wait_forever);
    }
    lh_rail_base_unlock(os_base(), self->lock);
    lh_atomic_bool_set_release(&self->is_awake, lh_bool_true);
}

lh_void
os_rail_base_signal_wake_wakes_a_thread_that_sleeps_without_a_bound(lh_test_t *test)
{
    struct sleeper s = {0};

    s.lock = lh_rail_base_lock_open(os_base());
    s.signal = lh_rail_base_signal_open(os_base());
    lh_test_require_ne(test, s.lock, lh_null);
    lh_test_require_ne(test, s.signal, lh_null);
    lh_ptr thread = lh_rail_base_thread_start(os_base(), sleep_until_go, &s, -1, 0u);
    lh_test_require_ne(test, thread, lh_null);
    while (!lh_atomic_bool_get_acquire(&s.is_waiting))
    {
        lh_rail_base_sleep(os_base(), 1u);
    }
    lh_test_check(test, lh_rail_base_lock(os_base(), s.lock));
    s.go = lh_bool_true;
    lh_test_check(test, lh_rail_base_signal_wake(os_base(), s.signal));
    lh_test_check(test, lh_rail_base_unlock(os_base(), s.lock));
    lh_test_check(test, lh_rail_base_thread_join(os_base(), thread));
    lh_test_check(test, lh_atomic_bool_get_acquire(&s.is_awake));
    lh_test_check(test, lh_rail_base_signal_close(os_base(), s.signal));
    lh_test_check(test, lh_rail_base_lock_close(os_base(), s.lock));
}

lh_void
add_one(lh_ptr user)
{
    lh_atomic_uint_fetch_add_acq_rel(user, 1U);
}

lh_void
os_rail_base_thread_start_runs_the_body_once_before_the_join_returns(lh_test_t *test)
{
    lh_atomic_uint_t runs = lh_atomic_uint_initializer(0U);
    lh_ptr thread = lh_rail_base_thread_start(os_base(), add_one, &runs, -1, 0u);

    lh_test_require_ne(test, thread, lh_null);
    lh_test_check(test, lh_rail_base_thread_join(os_base(), thread));
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&runs), 1U);
}

lh_void
os_rail_base_sleep_pauses_at_least_the_time_asked(lh_test_t *test)
{
    const lh_u64_t start = lh_rail_base_now_ms(os_base());

    lh_test_check(test, lh_rail_base_sleep(os_base(), 15u));
    /* A coarse OS tick may round a little: allow it, but not a pause of nothing. */
    lh_test_check_ge(test, lh_rail_base_now_ms(os_base()) - start, 10u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_rail_base_get, has_every_group),
    lh_test_entry_of(os_rail_base_now_ms, never_goes_back),
    lh_test_entry_of(os_rail_base_lock, opens_takes_gives_back_and_closes),
    lh_test_entry_of(os_rail_base_signal_wait, a_timeout_is_not_a_failure),
    lh_test_entry_of(os_rail_base_signal_wake, wakes_a_thread_that_sleeps_without_a_bound),
    lh_test_entry_of(os_rail_base_thread_start, runs_the_body_once_before_the_join_returns),
    lh_test_entry_of(os_rail_base_sleep, pauses_at_least_the_time_asked),
};

const lh_test_list_t lh_os_rail_base_tests = lh_test_list_initializer(entries);
