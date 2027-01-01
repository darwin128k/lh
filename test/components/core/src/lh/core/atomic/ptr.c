#include <lh/core/atomic/ptr.h>
#include <lh/core/atomic/ptr/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/thread.h>

lh_void
atomic_ptr_initializer_holds_its_value_before_any_store(lh_test_t *test)
{
    int target = 0;
    lh_atomic_ptr_t empty = lh_atomic_ptr_initializer(lh_null);
    lh_atomic_ptr_t set = lh_atomic_ptr_initializer(&target);
    lh_test_check_eq(test, lh_atomic_ptr_get_acquire(&empty), lh_null);
    lh_test_check_eq(test, lh_atomic_ptr_get_acquire(&set), &target);
}

lh_void
atomic_ptr_set_release_replaces_the_value_read_back(lh_test_t *test)
{
    int first = 0;
    int second = 0;
    lh_atomic_ptr_t slot = lh_atomic_ptr_initializer(lh_null);
    lh_atomic_ptr_set_release(&slot, &first);
    lh_test_check_eq(test, lh_atomic_ptr_get_acquire(&slot), &first);
    lh_atomic_ptr_set_release(&slot, &second);
    lh_test_check_eq(test, lh_atomic_ptr_get_acquire(&slot), &second);
    lh_atomic_ptr_set_release(&slot, lh_null);
    lh_test_check_eq(test, lh_atomic_ptr_get_acquire(&slot), lh_null);
}

struct payload
{
    lh_int_t a;
    lh_int_t b;
};

typedef struct payload payload_t;

struct handover
{
    payload_t seen;
    lh_atomic_ptr_t slot;
};

typedef struct handover handover_t;

lh_void
take_payload(lh_ptr context)
{
    handover_t *self = context;
    const payload_t *got = lh_atomic_ptr_get_acquire(&self->slot);

    while (got == lh_null)
    {
        lh_test_thread_yield();
        got = lh_atomic_ptr_get_acquire(&self->slot);
    }
    self->seen = *got;
}

/* The reader sees the object the writer finished before publishing it. */
lh_void
atomic_ptr_get_acquire_sees_what_was_written_before_the_release(lh_test_t *test)
{
    for (lh_int_t round = 0; round < 1000; ++round)
    {
        payload_t data = {0, 0};
        handover_t handover = {{-1, -1}, lh_atomic_ptr_initializer(lh_null)};
        lh_test_thread_t reader;

        lh_test_thread_start(&reader, take_payload, &handover);
        data.a = round;
        data.b = round + 1;
        lh_atomic_ptr_set_release(&handover.slot, &data);
        lh_test_thread_join(&reader);
        lh_test_require_eq(test, handover.seen.a, round);
        lh_test_require_eq(test, handover.seen.b, round + 1);
    }
}

lh_void
atomic_ptr_set_relaxed_stores_the_value(lh_test_t *test)
{
    int target = 0;
    lh_atomic_ptr_t slot = lh_atomic_ptr_initializer(lh_null);
    lh_atomic_ptr_set_relaxed(&slot, &target);
    lh_test_check_eq(test, lh_atomic_ptr_get_acquire(&slot), &target);
}

lh_void
atomic_ptr_exchange_acq_rel_returns_the_value_before(lh_test_t *test)
{
    int first = 0;
    int second = 0;
    lh_atomic_ptr_t slot = lh_atomic_ptr_initializer(&first);
    lh_test_check_eq(test, lh_atomic_ptr_exchange_acq_rel(&slot, &second), &first);
    lh_test_check_eq(test, lh_atomic_ptr_get_acquire(&slot), &second);
    lh_test_check_eq(test, lh_atomic_ptr_exchange_acq_rel(&slot, lh_null), &second);
}

#define TOKENS_PER_THREAD 10000
#define TOKEN_THREADS 4

struct exchanger
{
    lh_atomic_ptr_t *slot;
    lh_int_t *tokens;
    lh_usize_t seen;
};

typedef struct exchanger exchanger_t;

lh_void
exchange_tokens(lh_ptr context)
{
    exchanger_t *self = context;

    for (lh_usize_t i = 0u; i < TOKENS_PER_THREAD; ++i)
    {
        if (lh_atomic_ptr_exchange_acq_rel(self->slot, &self->tokens[i]) != lh_null)
        {
            ++self->seen;
        }
    }
}

/* Each exchange takes exactly one value: across threads every token is seen once. */
lh_void
atomic_ptr_exchange_acq_rel_hands_each_value_to_one_thread(lh_test_t *test)
{
    static lh_int_t tokens[TOKEN_THREADS * TOKENS_PER_THREAD];
    lh_atomic_ptr_t slot = lh_atomic_ptr_initializer(lh_null);
    exchanger_t exchangers[TOKEN_THREADS];
    lh_test_thread_t threads[TOKEN_THREADS];
    lh_usize_t seen = 0u;

    for (lh_usize_t i = 0u; i < TOKEN_THREADS; ++i)
    {
        exchangers[i].slot = &slot;
        exchangers[i].tokens = &tokens[i * TOKENS_PER_THREAD];
        exchangers[i].seen = 0u;
        lh_test_thread_start(&threads[i], exchange_tokens, &exchangers[i]);
    }
    for (lh_usize_t i = 0u; i < TOKEN_THREADS; ++i)
    {
        lh_test_thread_join(&threads[i]);
        seen += exchangers[i].seen;
    }
    if (lh_atomic_ptr_exchange_acq_rel(&slot, lh_null) != lh_null)
    {
        ++seen;
    }
    lh_test_check_eq(test, seen, TOKEN_THREADS * TOKENS_PER_THREAD);
}

lh_void
atomic_ptr_death_rejects_null_object(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_atomic_ptr_get_acquire(lh_null));
    lh_test_check_death_of_assert(test, lh_atomic_ptr_set_release(lh_null, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(atomic_ptr_initializer, holds_its_value_before_any_store),
    lh_test_entry_of(atomic_ptr_set_release, replaces_the_value_read_back),
    lh_test_entry_of(atomic_ptr_get_acquire, sees_what_was_written_before_the_release),
    lh_test_entry_of(atomic_ptr_set_relaxed, stores_the_value),
    lh_test_entry_of(atomic_ptr_exchange_acq_rel, returns_the_value_before),
    lh_test_entry_of(atomic_ptr_exchange_acq_rel, hands_each_value_to_one_thread),
    lh_test_entry_of(atomic_ptr_death, rejects_null_object),
};

const lh_test_list_t lh_core_atomic_ptr_tests = lh_test_list_initializer(entries);
