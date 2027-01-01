#include <lh/core/atomic/bool.h>
#include <lh/core/atomic/bool/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/thread.h>

lh_void
atomic_bool_initializer_holds_its_value_before_any_store(lh_test_t *test)
{
    lh_atomic_bool_t off = lh_atomic_bool_initializer(lh_bool_false);
    lh_atomic_bool_t on = lh_atomic_bool_initializer(lh_bool_true);
    lh_test_check(test, !lh_atomic_bool_get_acquire(&off));
    lh_test_check(test, lh_atomic_bool_get_acquire(&on));
}

lh_void
atomic_bool_get_value_is_the_counter_that_holds_the_flag(lh_test_t *test)
{
    lh_atomic_bool_t flag = lh_atomic_bool_initializer(lh_bool_true);
    lh_test_check_eq(test, lh_atomic_uint_get_relaxed(lh_atomic_bool_get_value(&flag)), 1U);
    lh_test_check_eq(test, lh_atomic_bool_get_value(&flag), lh_atomic_bool_get_value_mut(&flag));
}

lh_void
atomic_bool_set_relaxed_and_release_store_the_flag(lh_test_t *test)
{
    lh_atomic_bool_t flag = lh_atomic_bool_initializer(lh_bool_false);
    lh_atomic_bool_set_relaxed(&flag, lh_bool_true);
    lh_test_check(test, lh_atomic_bool_get_acquire(&flag));
    lh_atomic_bool_set_release(&flag, lh_bool_false);
    lh_test_check(test, !lh_atomic_bool_get_acquire(&flag));
}

lh_void
atomic_bool_exchange_acq_rel_returns_whether_it_was_set(lh_test_t *test)
{
    lh_atomic_bool_t flag = lh_atomic_bool_initializer(lh_bool_true);
    lh_test_check(test, lh_atomic_bool_exchange_acq_rel(&flag, lh_bool_false));
    lh_test_check(test, !lh_atomic_bool_exchange_acq_rel(&flag, lh_bool_false));
    lh_test_check(test, !lh_atomic_bool_get_acquire(&flag));
}

struct handover
{
    lh_int_t data;
    lh_int_t seen;
    lh_atomic_bool_t pending;
};

typedef struct handover handover_t;

lh_void
bool_take_data(lh_ptr context)
{
    handover_t *self = context;

    while (!lh_atomic_bool_exchange_acq_rel(&self->pending, lh_bool_false))
    {
        lh_test_thread_yield();
    }
    self->seen = self->data;
}

/* The thread that clears the flag sees what the setter did before setting it. */
lh_void
atomic_bool_exchange_acq_rel_sees_what_was_written_before_the_set(lh_test_t *test)
{
    for (lh_int_t round = 0; round < 1000; ++round)
    {
        handover_t handover = {0, -1, lh_atomic_bool_initializer(lh_bool_false)};
        lh_test_thread_t taker;

        lh_test_thread_start(&taker, bool_take_data, &handover);
        handover.data = round + 1;
        lh_atomic_bool_set_release(&handover.pending, lh_bool_true);
        lh_test_thread_join(&taker);
        lh_test_require_eq(test, handover.seen, round + 1);
    }
}

lh_void
atomic_bool_death_rejects_null_flag(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_atomic_bool_get_acquire(lh_null));
    lh_test_check_death_of_assert(test, lh_atomic_bool_set_release(lh_null, lh_bool_true));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(atomic_bool_initializer, holds_its_value_before_any_store),
    lh_test_entry_of(atomic_bool_get_value, is_the_counter_that_holds_the_flag),
    lh_test_entry_of(atomic_bool_set, relaxed_and_release_store_the_flag),
    lh_test_entry_of(atomic_bool_exchange_acq_rel, returns_whether_it_was_set),
    lh_test_entry_of(atomic_bool_exchange_acq_rel, sees_what_was_written_before_the_set),
    lh_test_entry_of(atomic_bool_death, rejects_null_flag),
};

const lh_test_list_t lh_core_atomic_bool_tests = lh_test_list_initializer(entries);
