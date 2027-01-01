#include <lh/core/atomic/option.h>
#include <lh/core/atomic/uint.h>
#include <lh/core/atomic/uint/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/thread.h>

lh_void
atomic_uint_initializer_holds_its_value_before_any_store(lh_test_t *test)
{
    lh_atomic_uint_t counter = lh_atomic_uint_initializer(7U);
    lh_test_check_eq(test, lh_atomic_uint_get_relaxed(&counter), 7U);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&counter), 7U);
}

lh_void
atomic_uint_is_lock_free_follows_how_the_atomics_are_built(lh_test_t *test)
{
#if LH_LIBRARY_OPTION_ATOMIC == LH_ATOMIC_CRITICAL
    lh_test_check(test, !lh_atomic_uint_is_lock_free());
#else
    lh_test_check(test, lh_atomic_uint_is_lock_free());
#endif
}

lh_void
atomic_uint_set_relaxed_and_release_store_the_value(lh_test_t *test)
{
    lh_atomic_uint_t counter = lh_atomic_uint_initializer(0U);
    lh_atomic_uint_set_relaxed(&counter, 3U);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&counter), 3U);
    lh_atomic_uint_set_release(&counter, 9U);
    lh_test_check_eq(test, lh_atomic_uint_get_relaxed(&counter), 9U);
}

lh_void
atomic_uint_fetch_add_returns_the_value_before_and_wraps(lh_test_t *test)
{
    lh_atomic_uint_t counter = lh_atomic_uint_initializer(5U);
    lh_test_check_eq(test, lh_atomic_uint_fetch_add_relaxed(&counter, 2U), 5U);
    lh_test_check_eq(test, lh_atomic_uint_fetch_add_acq_rel(&counter, 3U), 7U);
    lh_test_check_eq(test, lh_atomic_uint_get_relaxed(&counter), 10U);
    lh_atomic_uint_set_relaxed(&counter, ~0U);
    lh_test_check_eq(test, lh_atomic_uint_fetch_add_relaxed(&counter, 1U), ~0U);
    lh_test_check_eq(test, lh_atomic_uint_get_relaxed(&counter), 0U);
}

lh_void
atomic_uint_exchange_acq_rel_returns_the_value_before(lh_test_t *test)
{
    lh_atomic_uint_t counter = lh_atomic_uint_initializer(4U);
    lh_test_check_eq(test, lh_atomic_uint_exchange_acq_rel(&counter, 11U), 4U);
    lh_test_check_eq(test, lh_atomic_uint_get_relaxed(&counter), 11U);
}

#define COUNTING_THREADS 4
#define ADDITIONS_PER_THREAD 20000

lh_void
add_many_times(lh_ptr context)
{
    for (lh_usize_t i = 0u; i < ADDITIONS_PER_THREAD; ++i)
    {
        lh_atomic_uint_fetch_add_relaxed(context, 1U);
    }
}

/* Every addition from every thread counts, none is lost. */
lh_void
atomic_uint_fetch_add_no_increment_is_lost_across_threads(lh_test_t *test)
{
    lh_atomic_uint_t counter = lh_atomic_uint_initializer(0U);
    lh_test_thread_t threads[COUNTING_THREADS];

    for (lh_usize_t i = 0u; i < COUNTING_THREADS; ++i)
    {
        lh_test_thread_start(&threads[i], add_many_times, &counter);
    }
    for (lh_usize_t i = 0u; i < COUNTING_THREADS; ++i)
    {
        lh_test_thread_join(&threads[i]);
    }
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&counter),
                     COUNTING_THREADS * ADDITIONS_PER_THREAD);
}

struct handover
{
    lh_int_t data;
    lh_int_t seen;
    lh_atomic_uint_t ready;
};

typedef struct handover handover_t;

lh_void
uint_take_data(lh_ptr context)
{
    handover_t *self = context;

    while (lh_atomic_uint_get_acquire(&self->ready) == 0U)
    {
        lh_test_thread_yield();
    }
    self->seen = self->data;
}

/* The reader sees what the writer did before its release. */
lh_void
atomic_uint_get_acquire_sees_what_was_written_before_the_release(lh_test_t *test)
{
    for (lh_int_t round = 0; round < 1000; ++round)
    {
        handover_t handover = {0, -1, lh_atomic_uint_initializer(0U)};
        lh_test_thread_t reader;

        lh_test_thread_start(&reader, uint_take_data, &handover);
        handover.data = round + 1;
        lh_atomic_uint_set_release(&handover.ready, 1U);
        lh_test_thread_join(&reader);
        lh_test_require_eq(test, handover.seen, round + 1);
    }
}

lh_void
atomic_uint_fetch_sub_returns_the_old_value_and_wraps(lh_test_t *test)
{
    lh_atomic_uint_t counter = lh_atomic_uint_initializer(5U);
    lh_test_check_eq(test, lh_atomic_uint_fetch_sub_acq_rel(&counter, 2U), 5U);
    lh_test_check_eq(test, lh_atomic_uint_get_relaxed(&counter), 3U);
    lh_test_check_eq(test, lh_atomic_uint_fetch_sub_acq_rel(&counter, 4U), 3U);
    lh_test_check_eq(test, lh_atomic_uint_get_relaxed(&counter), ~0U);
}

lh_void
atomic_uint_try_compare_exchange_stores_only_over_the_expected_value(lh_test_t *test)
{
    lh_atomic_uint_t counter = lh_atomic_uint_initializer(7U);
    lh_test_check(test, !lh_atomic_uint_try_compare_exchange_acq_rel(&counter, 6U, 1U));
    lh_test_check_eq(test, lh_atomic_uint_get_relaxed(&counter), 7U);
    lh_test_check(test, lh_atomic_uint_try_compare_exchange_acq_rel(&counter, 7U, 1U));
    lh_test_check_eq(test, lh_atomic_uint_get_relaxed(&counter), 1U);
}

#define COUNTER_BOUND 3U

struct bounded
{
    lh_atomic_uint_t *counter;
    lh_bool_t passed;
};

typedef struct bounded bounded_t;

lh_void
increment_below_bound(lh_ptr context)
{
    bounded_t *self = context;

    for (lh_usize_t i = 0u; i < 20000u; ++i)
    {
        const lh_uint_t seen = lh_atomic_uint_get_acquire(self->counter);

        if (seen >= COUNTER_BOUND ||
            !lh_atomic_uint_try_compare_exchange_acq_rel(self->counter, seen, seen + 1U))
        {
            continue;
        }
        if (lh_atomic_uint_get_relaxed(self->counter) > COUNTER_BOUND)
        {
            self->passed = lh_bool_true;
        }
        lh_atomic_uint_fetch_sub_acq_rel(self->counter, 1U);
    }
}

/* A bounded counter built from compare-exchange never passes its bound, and
   every increment that succeeded is matched by a decrement. */
lh_void
atomic_uint_try_compare_exchange_bounded_increment_across_threads(lh_test_t *test)
{
    lh_atomic_uint_t counter = lh_atomic_uint_initializer(0U);
    bounded_t bounded[COUNTING_THREADS];
    lh_test_thread_t threads[COUNTING_THREADS];

    for (lh_usize_t i = 0u; i < COUNTING_THREADS; ++i)
    {
        bounded[i].counter = &counter;
        bounded[i].passed = lh_bool_false;
        lh_test_thread_start(&threads[i], increment_below_bound, &bounded[i]);
    }
    for (lh_usize_t i = 0u; i < COUNTING_THREADS; ++i)
    {
        lh_test_thread_join(&threads[i]);
        lh_test_check(test, !bounded[i].passed);
    }
    lh_test_check_eq(test, lh_atomic_uint_get_relaxed(&counter), 0U);
}

lh_void
atomic_uint_death_rejects_null_counter(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_atomic_uint_get_relaxed(lh_null));
    lh_test_check_death_of_assert(test, lh_atomic_uint_set_release(lh_null, 0U));
    lh_test_check_death_of_assert(test, lh_atomic_uint_fetch_add_acq_rel(lh_null, 1U));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(atomic_uint_initializer, holds_its_value_before_any_store),
    lh_test_entry_of(atomic_uint_is_lock_free, follows_how_the_atomics_are_built),
    lh_test_entry_of(atomic_uint_set, relaxed_and_release_store_the_value),
    lh_test_entry_of(atomic_uint_fetch_add, returns_the_value_before_and_wraps),
    lh_test_entry_of(atomic_uint_exchange_acq_rel, returns_the_value_before),
    lh_test_entry_of(atomic_uint_fetch_add, no_increment_is_lost_across_threads),
    lh_test_entry_of(atomic_uint_get_acquire, sees_what_was_written_before_the_release),
    lh_test_entry_of(atomic_uint_fetch_sub, returns_the_old_value_and_wraps),
    lh_test_entry_of(atomic_uint_try_compare_exchange, stores_only_over_the_expected_value),
    lh_test_entry_of(atomic_uint_try_compare_exchange, bounded_increment_across_threads),
    lh_test_entry_of(atomic_uint_death, rejects_null_counter),
};

const lh_test_list_t lh_core_atomic_uint_tests = lh_test_list_initializer(entries);
