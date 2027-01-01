#include <lh/rail/queue.h>
#include <lh/rail/task/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/thread.h>

enum
{
    producers = 4,
    per_producer = 20000
};

lh_void
queue_no_work(lh_ptr user, lh_ptr local)
{
    (lh_void) user;
    (lh_void) local;
}

/* A task that says who pushed it and in which order. */
struct item
{
    lh_rail_task_t task;
    int producer;
    int sequence;
};

typedef struct item item_t;

lh_void
item_init(struct item *self, int producer, int sequence)
{
    lh_rail_task_init(&self->task, queue_no_work, lh_null, lh_null, lh_null);
    self->producer = producer;
    self->sequence = sequence;
}

lh_void
rail_queue_init_starts_empty(lh_test_t *test)
{
    lh_rail_queue_t queue;
    lh_rail_queue_init(&queue);
    lh_test_check_eq(test, lh_rail_queue_try_pop(&queue), lh_null);
    lh_test_check_eq(test, lh_rail_queue_get_front(&queue), lh_rail_queue_get_stub_mut(&queue));
}

lh_void
rail_queue_try_pop_returns_tasks_first_in_first_out(lh_test_t *test)
{
    lh_rail_queue_t queue;
    lh_rail_queue_init(&queue);
    struct item items[5];
    for (int i = 0; i < 5; ++i)
    {
        item_init(&items[i], 0, i);
        lh_rail_queue_push(&queue, &items[i].task);
    }
    for (int i = 0; i < 5; ++i)
    {
        lh_test_check_eq(test, lh_rail_queue_try_pop(&queue), &items[i].task);
    }
    lh_test_check_eq(test, lh_rail_queue_try_pop(&queue), lh_null);
}

/* The stub goes round and round: the queue drains and fills many times. */
lh_void
rail_queue_try_pop_survives_draining_again_and_again(lh_test_t *test)
{
    lh_rail_queue_t queue;
    lh_rail_queue_init(&queue);
    struct item a;
    item_init(&a, 0, 0);
    struct item b;
    item_init(&b, 0, 1);
    for (int round = 0; round < 100; ++round)
    {
        lh_rail_queue_push(&queue, &a.task);
        lh_test_check_eq(test, lh_rail_queue_try_pop(&queue), &a.task);
        lh_test_check_eq(test, lh_rail_queue_try_pop(&queue), lh_null);
        lh_rail_queue_push(&queue, &a.task);
        lh_rail_queue_push(&queue, &b.task);
        lh_test_check_eq(test, lh_rail_queue_try_pop(&queue), &a.task);
        lh_test_check_eq(test, lh_rail_queue_try_pop(&queue), &b.task);
        lh_test_check_eq(test, lh_rail_queue_try_pop(&queue), lh_null);
    }
}

/* Many producers, one consumer: every task comes out exactly once, and each
   producer's tasks come out in that producer's order. */
struct push_side
{
    lh_rail_queue_t *queue;
    struct item *items;
};

typedef struct push_side push_side_t;

lh_void
push_all(lh_ptr context)
{
    struct push_side *p = (struct push_side *)context;
    for (int i = 0; i < per_producer; ++i)
    {
        lh_rail_queue_push(p->queue, &p->items[i].task);
    }
}

lh_void
rail_queue_push_many_producers_one_consumer(lh_test_t *test)
{
    static struct item items[producers * per_producer];
    for (int i = 0; i < producers * per_producer; ++i)
    {
        item_init(&items[i], i / per_producer, i % per_producer);
    }
    lh_rail_queue_t queue;
    lh_rail_queue_init(&queue);
    struct push_side all[producers];
    lh_test_thread_t threads[producers];
    for (int p = 0; p < producers; ++p)
    {
        all[p].queue = &queue;
        all[p].items = &items[p * per_producer];
        lh_test_thread_start(&threads[p], push_all, &all[p]);
    }
    int next_of[producers] = {0, 0, 0, 0};
    int taken = 0;
    lh_bool_t in_order = lh_bool_true;
    while (taken < producers * per_producer)
    {
        lh_rail_task_t *task = lh_rail_queue_try_pop(&queue);
        if (task == lh_null)
        {
            lh_test_thread_yield();
            continue;
        }
        const struct item *it = (const struct item *)task;
        in_order = in_order && it->sequence == next_of[it->producer];
        next_of[it->producer] = it->sequence + 1;
        ++taken;
    }
    for (int p = 0; p < producers; ++p)
    {
        lh_test_thread_join(&threads[p]);
    }
    lh_test_check(test, in_order);
    lh_test_check_eq(test, lh_rail_queue_try_pop(&queue), lh_null);
    for (int p = 0; p < producers; ++p)
    {
        lh_test_check_eq(test, next_of[p], per_producer);
    }
}

lh_void
rail_queue_death_rejects_null_queue(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_rail_queue_try_pop(lh_null));
    lh_test_check_death_of_assert(test, lh_rail_queue_get_front(lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(rail_queue_init, starts_empty),
    lh_test_entry_of(rail_queue_try_pop, returns_tasks_first_in_first_out),
    lh_test_entry_of(rail_queue_try_pop, survives_draining_again_and_again),
    lh_test_entry_of(rail_queue_push, many_producers_one_consumer),
    lh_test_entry_of(rail_queue_death, rejects_null_queue),
};

const lh_test_list_t lh_rail_queue_tests = lh_test_list_initializer(entries);
