#ifndef _GNU_SOURCE
#    define _GNU_SOURCE
#endif

#include <lh/core/atomic/uint.h>
#include <lh/core/library/fallback.h>
#include <lh/os.h>
#include <lh/os/condition.h>
#include <lh/os/error/code.h>
#include <lh/os/mutex.h>
#include <lh/os/system.h>
#include <lh/os/system/tick.h>
#include <lh/os/thread.h>
#include <lh/os/tick.h>
#include <lh/test/alloc/meter.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/deadline.h>

#if defined(_WIN32)
#    include <windows.h>
#else
#    include <pthread.h>
#    include <sched.h>
#endif

enum
{
    waiters_count = 3,
    workers_count = 4,
    /* How often every worker adds one. */
    additions_count = 10000,
    /* How often the whole exchange is repeated. */
    rounds_count = 20
};

/* What the threads of one round share, under `mutex`. */
struct group
{
    lh_test_t *test;
    lh_os_mutex_t mutex;
    lh_os_condition_t ready, wake;
    int waiting, permits, finished, counter;
};

/* Wait for a permit: predicate-based waiting and one/all-waiter notification. */
lh_void
wait_for_permit(lh_ptr user)
{
    struct group *self = user;

    lh_test_require(self->test, lh_os_mutex_lock(&self->mutex));
    ++self->waiting;
    lh_test_check(self->test, lh_os_condition_signal(&self->ready));
    while (!self->permits && lh_os_condition_wait(&self->wake, &self->mutex))
    {
    }
    lh_test_check_gt(self->test, self->permits, 0);
    --self->permits;
    ++self->finished;
    lh_test_check(self->test, lh_os_condition_signal(&self->ready));
    lh_test_check(self->test, lh_os_mutex_unlock(&self->mutex));
}

/* Add to a counter the other workers add to as well: mutual exclusion. */
lh_void
increment(lh_ptr user)
{
    struct group *self = user;

    for (int i = 0; i < additions_count; ++i)
    {
        lh_test_require(self->test, lh_os_mutex_lock(&self->mutex));
        ++self->counter;
        lh_test_require(self->test, lh_os_mutex_unlock(&self->mutex));
    }
}

/* Record that the body of a thread ran. */
lh_void
concurrency_count_call(lh_ptr user)
{
    lh_atomic_uint_fetch_add_acq_rel(user, 1U);
}

struct self_join
{
    lh_test_t *test;
    lh_os_mutex_t gate;
    lh_os_thread_t thread;
    lh_bool_t is_refused;
};

/* A thread cannot join itself, and trying does not use its handle up. */
lh_void
refuse_self_join(lh_ptr user)
{
    struct self_join *self = user;

    lh_test_require(self->test, lh_os_mutex_lock(&self->gate));
    self->is_refused = !lh_os_thread_join(&self->thread);
    lh_test_check(self->test, lh_os_mutex_unlock(&self->gate));
}

struct affinity
{
    lh_test_t *test;
    int expected;
    lh_bool_t is_matched;
};

/* An explicit CPU request is applied to the running thread. */
lh_void
check_affinity(lh_ptr user)
{
    struct affinity *self = user;
#if defined(_WIN32)
    DWORD_PTR process_mask;
    DWORD_PTR system_mask;

    lh_test_require(self->test,
                    GetProcessAffinityMask(GetCurrentProcess(), &process_mask, &system_mask));
    const DWORD_PTR previous = SetThreadAffinityMask(GetCurrentThread(), process_mask);
    self->is_matched = previous == ((DWORD_PTR)1 << self->expected);
    lh_test_check(self->test,
                  previous != 0U && SetThreadAffinityMask(GetCurrentThread(), previous) != 0U);
#elif defined(__linux__)
    cpu_set_t set;

    lh_test_require_eq(self->test, pthread_getaffinity_np(pthread_self(), sizeof(set), &set), 0);
    self->is_matched = CPU_COUNT(&set) == 1 && CPU_ISSET(self->expected, &set);
#else
    self->is_matched = lh_bool_true;
#endif
}

/* ── storage of the native objects ───────────────────────────────────────── */

/* The native object lives in storage from the runtime allocator, and goes back
   to the same allocator on close even when the runtime slot changed since. */
lh_void
os_mutex_native_storage_comes_from_the_runtime_allocator(lh_test_t *test)
{
    lh_test_alloc_meter_t memory;
    lh_os_mutex_t mutex;

    lh_os_mutex_init(&mutex);
    lh_test_alloc_meter_init(&memory);
    const lh_bool_t is_open = lh_os_mutex_open(&mutex);
    lh_test_alloc_meter_deinit(&memory);
    lh_test_require(test, is_open);
    lh_test_check_eq(test, memory.taken, 1U);
    lh_test_check_eq(test, memory.returned, 0U);
    lh_test_check(test, lh_os_mutex_lock(&mutex));
    lh_test_check(test, lh_os_mutex_unlock(&mutex));
    lh_test_check(test, lh_os_mutex_close(&mutex));
    lh_test_check_eq(test, memory.returned, 1U);
}

lh_void
os_mutex_open_fails_without_memory(lh_test_t *test)
{
    lh_test_alloc_meter_t memory;
    lh_os_mutex_t mutex;

    lh_os_mutex_init(&mutex);
    lh_test_alloc_meter_init(&memory);
    memory.left = 0U;
    lh_test_check(test, !lh_os_mutex_open(&mutex));
    lh_test_check_eq(test, lh_os_get_last_error_code(), lh_os_error_code_out_of_memory);
    lh_test_check_eq(test, lh_os_mutex_get_handle(&mutex), lh_null);
    lh_test_check(test, lh_os_mutex_close(&mutex));
    lh_test_alloc_meter_deinit(&memory);
}

lh_void
os_condition_native_storage_comes_from_the_runtime_allocator(lh_test_t *test)
{
    lh_test_alloc_meter_t memory;
    lh_os_condition_t condition;

    lh_os_condition_init(&condition);
    lh_test_alloc_meter_init(&memory);
    const lh_bool_t is_open = lh_os_condition_open(&condition);
    lh_test_alloc_meter_deinit(&memory);
    lh_test_require(test, is_open);
    lh_test_check_eq(test, memory.taken, 1U);
    lh_test_check(test, lh_os_condition_signal(&condition));
    lh_test_check(test, lh_os_condition_close(&condition));
    lh_test_check_eq(test, memory.returned, 1U);
}

lh_void
os_condition_open_fails_without_memory(lh_test_t *test)
{
    lh_test_alloc_meter_t memory;
    lh_os_condition_t condition;

    lh_os_condition_init(&condition);
    lh_test_alloc_meter_init(&memory);
    memory.left = 0U;
    lh_test_check(test, !lh_os_condition_open(&condition));
    lh_test_check_eq(test, lh_os_get_last_error_code(), lh_os_error_code_out_of_memory);
    lh_test_check_eq(test, lh_os_condition_get_handle(&condition), lh_null);
    lh_test_alloc_meter_deinit(&memory);
}

lh_void
os_thread_native_storage_comes_from_the_runtime_allocator(lh_test_t *test)
{
    lh_test_alloc_meter_t memory;
    lh_atomic_uint_t calls = {0};
    lh_os_thread_t thread;

    lh_os_thread_init(&thread);
    lh_test_alloc_meter_init(&memory);
    const lh_bool_t is_started = lh_os_thread_start(&thread, concurrency_count_call, &calls, -1, 0);
    lh_test_alloc_meter_deinit(&memory);
    lh_test_require(test, is_started);
    lh_test_check_eq(test, memory.taken, 1U);
    lh_test_require(test, lh_os_thread_join(&thread));
    lh_test_check_eq(test, memory.returned, 1U);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&calls), 1U);
}

lh_void
os_thread_a_rejected_start_gives_its_storage_back(lh_test_t *test)
{
    lh_test_alloc_meter_t memory;
    lh_atomic_uint_t calls = {0};
    lh_os_thread_t thread;

    lh_os_thread_init(&thread);
    lh_test_alloc_meter_init(&memory);
    lh_test_check(test, !lh_os_thread_start(&thread, concurrency_count_call, &calls, -2, 0));
    lh_test_alloc_meter_deinit(&memory);
    lh_test_check_eq(test, memory.taken, memory.returned);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&calls), 0U);
}

lh_void
os_thread_start_fails_without_memory(lh_test_t *test)
{
    lh_test_alloc_meter_t memory;
    lh_atomic_uint_t calls = {0};
    lh_os_thread_t thread;

    lh_os_thread_init(&thread);
    lh_test_alloc_meter_init(&memory);
    memory.left = 0U;
    lh_test_check(test, !lh_os_thread_start(&thread, concurrency_count_call, &calls, -1, 0));
    lh_test_check_eq(test, lh_os_get_last_error_code(), lh_os_error_code_out_of_memory);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&calls), 0U);
    lh_test_alloc_meter_deinit(&memory);
}

/* ── clock and threads ───────────────────────────────────────────────────── */

lh_void
os_clock_monotonic_sleep_and_invalid_output(lh_test_t *test)
{
    const lh_u64_t before = lh_os_tick_us();

    lh_test_check_gt(test, before, 0U);
    lh_test_check(test, lh_os_thread_sleep(12));
    lh_test_check_ge(test, lh_os_tick_us() - before, 12000U);
    lh_test_check_ge(test, lh_os_tick_ms64(), before / 1000U);
    lh_test_check(test, !lh_os_system_tick_us(lh_null));
    lh_test_check_ne(test, lh_os_system_get_last_error_code(), 0U);
}

lh_void
os_thread_invalid_starts_never_run_callbacks_and_join_is_idempotent(lh_test_t *test)
{
    lh_atomic_uint_t calls = {0};
    lh_os_thread_t thread;

    lh_os_thread_init(&thread);
    lh_test_check(test, lh_os_thread_join(&thread));
    lh_test_check(test, !lh_os_thread_start(&thread, lh_null, lh_null, -1, 0));
    lh_test_check(test, !lh_os_thread_start(&thread, concurrency_count_call, &calls, -2, 0));
    lh_test_check(test, !lh_os_thread_start(&thread, concurrency_count_call, &calls, 1024, 0));
    lh_test_check(test, !lh_os_thread_start(&thread, concurrency_count_call, &calls, -1, 128));
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&calls), 0U);
    lh_test_check(test, lh_os_thread_start(&thread, concurrency_count_call, &calls, -1, 0));
    lh_test_check(test, !lh_os_thread_start(&thread, concurrency_count_call, &calls, -1, 0));
    lh_test_check(test, lh_os_thread_join(&thread));
    lh_test_check(test, lh_os_thread_join(&thread));
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&calls), 1U);
}

lh_void
os_thread_self_join_preserves_worker_and_owner_error(lh_test_t *test)
{
    struct self_join self = {0};

    self.test = test;
    lh_os_thread_init(&self.thread);
    lh_os_mutex_init(&self.gate);
    lh_test_require(test, lh_os_mutex_open(&self.gate));
    /* The gate keeps the thread back until its handle is stored. */
    lh_test_require(test, lh_os_mutex_lock(&self.gate));
    const lh_u32_t owner_error = lh_os_system_get_last_error_code();
    lh_test_check(test, lh_os_thread_start(&self.thread, refuse_self_join, &self, -1, 0));
    lh_test_check(test, lh_os_mutex_unlock(&self.gate));
    lh_test_check(test, lh_os_thread_join(&self.thread));
    lh_test_check(test, self.is_refused);
#if (LH_LIBRARY_OPTION_THREAD_LOCAL == LH_LIBRARY_OPTION_ON)
    /* The captured error is per thread only with thread-local storage; with
       THREAD_LOCAL=OFF every thread shares one slot, so the worker's error stays. */
    lh_test_check_eq(test, lh_os_system_get_last_error_code(), owner_error);
#else
    (lh_void) owner_error;
#endif
    lh_test_check(test, lh_os_mutex_close(&self.gate));
}

/* ── conditions ──────────────────────────────────────────────────────────── */

/* Whether `*value` becomes `wanted` in time; the mutex is held before and after. */
lh_bool_t
wait_locked(struct group *self, const int *value, int wanted)
{
    lh_test_os_deadline_t end;

    lh_test_os_deadline_init(&end, LH_TEST_OS_DEADLINE_MS);
    while (*value != wanted)
    {
        const lh_bool_t is_unlocked = lh_os_mutex_unlock(&self->mutex);
        const lh_bool_t is_in_time = lh_test_os_deadline_wait(&end);

        if (!is_unlocked || !lh_os_mutex_lock(&self->mutex) || !is_in_time)
        {
            return lh_bool_false;
        }
    }
    return lh_bool_true;
}

/* Three threads wait; one signal lets one of them go and one broadcast the others. */
lh_void
check_notification(lh_test_t *test, struct group *self)
{
    lh_os_thread_t waiters[waiters_count];

    lh_test_require(test, lh_os_mutex_lock(&self->mutex));
    for (int i = 0; i < waiters_count; ++i)
    {
        lh_os_thread_init(&waiters[i]);
        lh_test_check(test, lh_os_thread_start(&waiters[i], wait_for_permit, self, -1, 0));
    }
    lh_test_check(test, wait_locked(self, &self->waiting, waiters_count));
    self->permits = 1;
    lh_test_check(test, lh_os_condition_signal(&self->wake));
    lh_test_check(test, wait_locked(self, &self->finished, 1));
    lh_test_check_eq(test, self->permits, 0);
    self->permits = waiters_count - self->finished;
    lh_test_check(test, lh_os_condition_broadcast(&self->wake));
    lh_test_check(test, lh_os_mutex_unlock(&self->mutex));
    for (int i = 0; i < waiters_count; ++i)
    {
        lh_test_check(test, lh_os_thread_join(&waiters[i]));
    }
    lh_test_check_eq(test, self->finished, waiters_count);
}

lh_void
check_exclusion(lh_test_t *test, struct group *self)
{
    lh_os_thread_t workers[workers_count];

    for (int i = 0; i < workers_count; ++i)
    {
        lh_os_thread_init(&workers[i]);
        lh_test_check(test, lh_os_thread_start(&workers[i], increment, self, -1, 0));
    }
    for (int i = 0; i < workers_count; ++i)
    {
        lh_test_check(test, lh_os_thread_join(&workers[i]));
    }
    lh_test_check_eq(test, self->counter, workers_count * additions_count);
}

lh_void
os_condition_signal_broadcast_and_mutex_contention(lh_test_t *test)
{
    for (int round = 0; round < rounds_count; ++round)
    {
        struct group group = {0};

        lh_test_at(test, round);
        group.test = test;
        lh_os_mutex_init(&group.mutex);
        lh_os_condition_init(&group.ready);
        lh_os_condition_init(&group.wake);
        lh_test_check(test, !lh_os_mutex_lock(&group.mutex));
        lh_test_check(test, !lh_os_condition_signal(&group.ready));
        lh_test_require(test, lh_os_mutex_open(&group.mutex));
        lh_test_check(test, !lh_os_mutex_open(&group.mutex));
        lh_test_require(test, lh_os_condition_open(&group.ready));
        lh_test_require(test, lh_os_condition_open(&group.wake));
        check_notification(test, &group);
        check_exclusion(test, &group);
        lh_test_check(test, lh_os_condition_close(&group.ready));
        lh_test_check(test, lh_os_condition_close(&group.wake));
        lh_test_check(test, lh_os_mutex_close(&group.mutex));
        lh_test_check(test, lh_os_mutex_close(&group.mutex));
    }
}

/* Nobody signals: the wait ends on its own, with the mutex held again. */
lh_void
os_condition_wait_for_returns_after_the_timeout(lh_test_t *test)
{
    lh_os_condition_t condition;
    lh_os_mutex_t mutex;

    lh_os_condition_init(&condition);
    lh_os_mutex_init(&mutex);
    lh_test_require(test, lh_os_condition_open(&condition));
    lh_test_require(test, lh_os_mutex_open(&mutex));
    lh_test_require(test, lh_os_mutex_lock(&mutex));
    const lh_u64_t before = lh_os_tick_us();
    lh_test_check(test, lh_os_condition_wait_for(&condition, &mutex, 50U));
    const lh_u64_t waited = (lh_os_tick_us() - before) / 1000U;
    lh_test_check_ge(test, waited, 30U);
    lh_test_check_lt(test, waited, 2000U);
    lh_test_check(test, lh_os_mutex_unlock(&mutex));
    lh_test_check(test, lh_os_mutex_close(&mutex));
    lh_test_check(test, lh_os_condition_close(&condition));
}

/* ── processors ──────────────────────────────────────────────────────────── */

/* The first processor this process may use, or may not; -1 when there is none to name. */
int
find_cpu(lh_bool_t is_available)
{
#if defined(_WIN32)
    DWORD_PTR mask;
    DWORD_PTR system_mask;

    if (!GetProcessAffinityMask(GetCurrentProcess(), &mask, &system_mask))
    {
        return -1;
    }
    for (int i = 0; i < (int)(8 * sizeof(mask)); ++i)
    {
        if (((mask >> i) & 1U) == (is_available ? 1U : 0U))
        {
            return i;
        }
    }
#elif defined(__linux__)
    cpu_set_t mask;

    /* A processor outside the mask may still be given: the mask is no limit here. */
    if (!is_available || pthread_getaffinity_np(pthread_self(), sizeof(mask), &mask) != 0)
    {
        return -1;
    }
    for (int i = 0; i < CPU_SETSIZE; ++i)
    {
        if (CPU_ISSET(i, &mask))
        {
            return i;
        }
    }
#else
    (lh_void) is_available;
#endif
    return -1;
}

lh_void
os_thread_applies_affinity_and_rejects_unavailable_cpu(lh_test_t *test)
{
    const int unavailable = find_cpu(lh_bool_false);
    struct affinity affinity = {test, find_cpu(lh_bool_true), lh_bool_false};
    lh_os_thread_t thread;

    lh_os_thread_init(&thread);
    if (unavailable >= 0)
    {
        lh_atomic_uint_t calls = {0};

        lh_test_check(test,
                      !lh_os_thread_start(&thread, concurrency_count_call, &calls, unavailable, 0));
        lh_test_check_eq(test, lh_atomic_uint_get_acquire(&calls), 0U);
    }
    lh_test_check(test,
                  lh_os_thread_start(&thread, check_affinity, &affinity, affinity.expected, 0));
    lh_test_check(test, lh_os_thread_join(&thread));
    lh_test_check(test, affinity.is_matched);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_mutex, native_storage_comes_from_the_runtime_allocator),
    lh_test_entry_of(os_mutex, open_fails_without_memory),
    lh_test_entry_of(os_condition, native_storage_comes_from_the_runtime_allocator),
    lh_test_entry_of(os_condition, open_fails_without_memory),
    lh_test_entry_of(os_thread, native_storage_comes_from_the_runtime_allocator),
    lh_test_entry_of(os_thread, a_rejected_start_gives_its_storage_back),
    lh_test_entry_of(os_thread, start_fails_without_memory),
    lh_test_entry_of(os_clock, monotonic_sleep_and_invalid_output),
    lh_test_entry_of(os_thread, invalid_starts_never_run_callbacks_and_join_is_idempotent),
    lh_test_entry_of(os_thread, self_join_preserves_worker_and_owner_error),
    lh_test_entry_of(os_condition, signal_broadcast_and_mutex_contention),
    lh_test_entry_of(os_condition, wait_for_returns_after_the_timeout),
    lh_test_entry_of(os_thread, applies_affinity_and_rejects_unavailable_cpu),
};

const lh_test_list_t lh_os_concurrency_tests = lh_test_list_initializer(entries);
