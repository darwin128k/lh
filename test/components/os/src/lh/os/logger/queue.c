#include <lh/core/atomic/bool.h>
#include <lh/core/atomic/uint.h>
#include <lh/core/attribute/unused.h>
#include <lh/os/logger/queue.h>
#include <lh/os/thread.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* A sink that keeps what it gets; `stall` holds the worker inside emit. */
struct memory_sink
{
    /* Every text, each with a bar after it. */
    lh_test_string_t text;
    lh_usize_t count;
    lh_atomic_uint_t flushes;
    lh_atomic_uint_t closes;
    lh_atomic_uint_t dropped;
    lh_atomic_bool_t stall;
    lh_atomic_bool_t stalled;
};

lh_void
memory_sink_emit(lh_ptr user, const lh_os_logger_record_t *record)
{
    struct memory_sink *self = user;

    while (lh_atomic_bool_get_acquire(&self->stall))
    {
        lh_atomic_bool_set_release(&self->stalled, lh_bool_true);
        LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(1U));
    }
    lh_test_string_append(&self->text, lh_os_logger_record_get_text(record));
    lh_test_string_append_char(&self->text, '|');
    ++self->count;
}

lh_void
memory_sink_flush(lh_ptr user)
{
    struct memory_sink *self = user;

    lh_atomic_uint_fetch_add_acq_rel(&self->flushes, 1U);
}

lh_void
memory_sink_close(lh_ptr user)
{
    struct memory_sink *self = user;

    lh_atomic_uint_fetch_add_acq_rel(&self->closes, 1U);
}

lh_void
memory_sink_drop(lh_ptr user, lh_u32_t count)
{
    struct memory_sink *self = user;

    lh_atomic_uint_fetch_add_acq_rel(&self->dropped, count);
}

/* An empty memory and the sink that fills it. */
lh_os_logger_sink_t
memory_sink_init(struct memory_sink *self)
{
    lh_os_logger_sink_t sink = {0};

    *self = (struct memory_sink){0};
    lh_os_logger_sink_set_emit_fn(&sink, memory_sink_emit);
    lh_os_logger_sink_set_flush_fn(&sink, memory_sink_flush);
    lh_os_logger_sink_set_close_fn(&sink, memory_sink_close);
    lh_os_logger_sink_set_dropped_fn(&sink, memory_sink_drop);
    lh_os_logger_sink_set_user(&sink, self);
    return sink;
}

/* One line of a log, pushed. */
lh_bool_t
push_text(lh_os_logger_queue_t *queue, const char *text)
{
    lh_os_logger_record_t record = {0};

    lh_os_logger_record_init_line(&record, 1U, lh_logger_level_info, 0, lh_null, text);
    return lh_os_logger_queue_push(queue, &record);
}

lh_void
os_logger_queue_records_reach_the_sink_in_order_and_sync_flushes(lh_test_t *test)
{
    struct memory_sink memory;
    const lh_os_logger_sink_t sink = memory_sink_init(&memory);
    lh_os_logger_queue_t *queue = lh_os_logger_queue_try_create(16U, 1000U, &sink);

    lh_test_require_ne(test, queue, lh_null);
    for (int i = 0; i < 10; ++i)
    {
        const char text[] = {(char)('0' + i), '\0'};

        lh_test_check(test, push_text(queue, text));
    }
    const lh_uint_t before = lh_atomic_uint_get_acquire(&memory.flushes);
    lh_test_check(test, lh_os_logger_queue_sync(queue, 5000U));
    lh_test_check_gt(test, lh_atomic_uint_get_acquire(&memory.flushes), before);
    lh_test_check_string_eq(test, memory.text, "0|1|2|3|4|5|6|7|8|9|");
    lh_os_logger_queue_destroy(queue);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&memory.closes), 1U);
}

lh_void
os_logger_queue_a_full_queue_drops_and_counts_and_the_sink_hears_of_it(lh_test_t *test)
{
    struct memory_sink memory;
    const lh_os_logger_sink_t sink = memory_sink_init(&memory);
    lh_os_logger_queue_t *queue = lh_os_logger_queue_try_create(4U, 1000U, &sink);
    int accepted = 0;

    lh_test_require_ne(test, queue, lh_null);
    lh_atomic_bool_set_release(&memory.stall, lh_bool_true);
    lh_test_require(test, push_text(queue, "x"));
    while (!lh_atomic_bool_get_acquire(&memory.stalled))
    {
        LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(1U));
    }
    /* The stalled record is still in its slot: three more fit, the rest drop. */
    for (int i = 0; i < 10; ++i)
    {
        accepted += push_text(queue, "x") ? 1 : 0;
    }
    lh_test_check_eq(test, accepted, 3);
    lh_test_check_eq(test, lh_os_logger_queue_get_dropped(queue), 7U);
    lh_atomic_bool_set_release(&memory.stall, lh_bool_false);
    lh_test_check(test, lh_os_logger_queue_sync(queue, 5000U));
    lh_test_check_eq(test, memory.count, 4U);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&memory.dropped), 7U);
    lh_os_logger_queue_destroy(queue);
}

lh_void
os_logger_queue_a_stalled_sink_makes_sync_time_out_and_destroy_drains(lh_test_t *test)
{
    struct memory_sink memory;
    const lh_os_logger_sink_t sink = memory_sink_init(&memory);
    lh_os_logger_queue_t *queue = lh_os_logger_queue_try_create(8U, 1000U, &sink);

    lh_test_require_ne(test, queue, lh_null);
    lh_atomic_bool_set_release(&memory.stall, lh_bool_true);
    lh_test_check(test, push_text(queue, "y"));
    lh_test_check(test, push_text(queue, "y"));
    lh_test_check(test, !lh_os_logger_queue_sync(queue, 50U));
    lh_atomic_bool_set_release(&memory.stall, lh_bool_false);
    lh_os_logger_queue_destroy(queue);
    lh_test_check_eq(test, memory.count, 2U);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&memory.closes), 1U);
}

lh_void
os_logger_queue_the_worker_flushes_on_its_period_without_a_sync(lh_test_t *test)
{
    struct memory_sink memory;
    const lh_os_logger_sink_t sink = memory_sink_init(&memory);
    lh_os_logger_queue_t *queue = lh_os_logger_queue_try_create(8U, 10U, &sink);

    lh_test_require_ne(test, queue, lh_null);
    /* Three periods of 10 ms are 30 ms, but a machine busy with other work may not run
       the worker that often: wait for the three flushes, up to five seconds, instead of
       a fixed 100 ms that a loaded machine misses. What is tested is that they come
       without a sync, not how fast the scheduler is. */
    for (int waited = 0; waited < 500 && lh_atomic_uint_get_acquire(&memory.flushes) < 3U; ++waited)
    {
        LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(10U));
    }
    lh_test_check_ge(test, lh_atomic_uint_get_acquire(&memory.flushes), 3U);
    lh_os_logger_queue_destroy(queue);
}

lh_void
os_logger_queue_bad_arguments_create_nothing(lh_test_t *test)
{
    struct memory_sink memory;
    lh_os_logger_sink_t sink = memory_sink_init(&memory);

    lh_test_check_eq(test, lh_os_logger_queue_try_create(3U, 100U, &sink), lh_null);
    lh_test_check_eq(test, lh_os_logger_queue_try_create(8U, 0U, &sink), lh_null);
    lh_test_check_eq(test, lh_os_logger_queue_try_create(8U, 100U, lh_null), lh_null);
    lh_os_logger_sink_set_flush_fn(&sink, lh_null);
    lh_test_check_eq(test, lh_os_logger_queue_try_create(8U, 100U, &sink), lh_null);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_logger_queue, records_reach_the_sink_in_order_and_sync_flushes),
    lh_test_entry_of(os_logger_queue, a_full_queue_drops_and_counts_and_the_sink_hears_of_it),
    lh_test_entry_of(os_logger_queue, a_stalled_sink_makes_sync_time_out_and_destroy_drains),
    lh_test_entry_of(os_logger_queue, the_worker_flushes_on_its_period_without_a_sync),
    lh_test_entry_of(os_logger_queue, bad_arguments_create_nothing),
};

const lh_test_list_t lh_os_logger_queue_tests = lh_test_list_initializer(entries);
