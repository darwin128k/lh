/**
 * @file spsc.c
 * @brief The ring of `lh/core/spsc.h` between two threads.
 */

#include <lh/core/atomic/bool.h>
#include <lh/core/spsc.h>
#include <lh/os/thread.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/deadline.h>

enum
{
    items_count = 100000,
    /* Milliseconds the whole exchange may take. */
    items_timeout = 30000
};

struct producer
{
    lh_spsc_t *queue;
    lh_atomic_bool_t stop;
    /* Whether it could sleep each time the ring was full. */
    lh_bool_t slept;
};

lh_void
produce(lh_ptr user)
{
    struct producer *self = user;

    for (lh_uint_t i = 0; i < items_count && !lh_atomic_bool_get_acquire(&self->stop); ++i)
    {
        while (!lh_spsc_push(self->queue, &i))
        {
            if (lh_atomic_bool_get_acquire(&self->stop))
            {
                return;
            }
            self->slept = lh_os_thread_sleep(0) && self->slept;
        }
    }
}

/* The next item, or lh_null when none came in time. */
const lh_uint_t *
wait_for_item(lh_spsc_t *queue, const lh_test_os_deadline_t *end)
{
    const lh_uint_t *item;

    while ((item = lh_spsc_peek(queue)) == lh_null)
    {
        if (lh_test_os_deadline_is_over(end) || !lh_os_thread_sleep(0))
        {
            return lh_null;
        }
    }
    return item;
}

lh_void
spsc_preserves_order_across_wraparound_and_threads(lh_test_t *test)
{
    lh_uint_t storage[8];
    struct producer producer = {0};
    lh_os_thread_t thread;
    lh_test_os_deadline_t end;
    lh_uint_t received = 0;

    producer.queue = lh_spsc_create(storage, 8, sizeof(storage[0]));
    producer.slept = lh_bool_true;
    lh_test_require_ne(test, producer.queue, lh_null);
    lh_os_thread_init(&thread);
    lh_test_require(test, lh_os_thread_start(&thread, produce, &producer, -1, 0));
    lh_test_os_deadline_init(&end, items_timeout);
    for (; received < items_count; ++received)
    {
        const lh_uint_t *item = wait_for_item(producer.queue, &end);

        if (item == lh_null || *item != received)
        {
            break;
        }
        lh_spsc_release(producer.queue);
    }
    lh_atomic_bool_set_release(&producer.stop, lh_bool_true);
    lh_test_check(test, lh_os_thread_join(&thread));
    /* The first item that was late or out of order. */
    lh_test_check_eq(test, received, items_count);
    lh_test_check(test, producer.slept);
    lh_test_check_eq(test, lh_spsc_peek(producer.queue), lh_null);
    lh_spsc_destroy(producer.queue);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(spsc, preserves_order_across_wraparound_and_threads),
};

const lh_test_list_t lh_core_spsc_tests = lh_test_list_initializer(entries);
