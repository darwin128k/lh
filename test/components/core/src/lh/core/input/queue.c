/**
 * @file queue.c
 * @brief ::lh_input_queue_t: order, wrap of the indices, overflow, folded moves, drain.
 */

#include <lh/core/input/queue.h>
#include <lh/core/input/queue/initializer.h>
#include <lh/test/check.h>
#include <lh/test/items.h>
#include <lh/test/list.h>

lh_input_event_t
move_to(int x, lh_tick_t time)
{
    lh_input_event_t event;

    lh_input_event_init_pointer(&event, lh_input_kind_pointer_move, lh_input_device_kind_mouse, 0U,
                                lh_input_button_none, lh_input_coord_from_int(x), 0, time);
    return event;
}

lh_input_event_t
key(lh_tick_t time)
{
    lh_input_event_t event;

    lh_input_event_init_key(&event, lh_key_tab, lh_bool_true, lh_bool_false, 0U, time);
    return event;
}

struct times
{
    lh_usize_t count;
    lh_tick_t items[16];
};

typedef struct times times_t;

lh_void
collect(lh_self_ptr self, const lh_input_event_t *event)
{
    times_t *times = self;

    times->items[times->count] = lh_input_event_get_time(event);
    ++times->count;
}

lh_void
input_queue_empty_initializer_matches_init(lh_test_t *test)
{
    lh_input_event_t storage[4];
    lh_input_queue_t declared = lh_input_queue_empty_initializer(storage, 4U);
    lh_input_queue_t initialized;

    lh_input_queue_init(&initialized, storage, 4U);
    lh_test_check_eq(test, lh_input_queue_get_capacity(&declared), 4U);
    lh_test_check_eq(test, lh_input_queue_get_count(&declared),
                     lh_input_queue_get_count(&initialized));
    lh_test_check(test, lh_input_queue_is_empty(&declared));
    lh_test_check_eq(test, lh_input_queue_get_dropped(&declared), 0U);
}

lh_void
input_queue_pops_in_push_order_across_many_wraps(lh_test_t *test)
{
    lh_tick_t next_in = 0U;
    lh_tick_t next_out = 0U;

    lh_input_event_t storage[3];
    lh_input_queue_t queue;
    lh_input_queue_init(&queue, storage, 3U);
    lh_input_event_t event;
    lh_test_check(test, !lh_input_queue_pop(&queue, &event));
    for (int round = 0; round < 50; ++round)
    {
        for (int i = 0; i < 2; ++i)
        {
            event = key(next_in++);
            lh_test_require(test, lh_input_queue_push(&queue, &event));
        }
        lh_test_check_eq(test, lh_input_queue_get_count(&queue), 2U);
        for (int i = 0; i < 2; ++i)
        {
            lh_test_require(test, lh_input_queue_pop(&queue, &event));
            lh_test_check_eq(test, lh_input_event_get_time(&event), next_out++);
        }
        lh_test_check(test, lh_input_queue_is_empty(&queue));
    }
}

lh_void
input_queue_full_ring_uses_every_slot_then_drops_and_counts(lh_test_t *test)
{
    lh_input_event_t storage[2];
    lh_input_queue_t queue;

    lh_input_queue_init(&queue, storage, 2U);
    lh_input_event_t event = key(1U);
    lh_test_check(test, lh_input_queue_push(&queue, &event));
    event = key(2U);
    lh_test_check(test, lh_input_queue_push(&queue, &event));
    lh_test_check_eq(test, lh_input_queue_get_count(&queue), 2U);
    event = key(3U);
    lh_test_check(test, !lh_input_queue_push(&queue, &event));
    lh_test_check_eq(test, lh_input_queue_get_dropped(&queue), 1U);
    lh_test_require(test, lh_input_queue_pop(&queue, &event));
    lh_test_check_eq(test, lh_input_event_get_time(&event), 1U);
    lh_test_require(test, lh_input_queue_pop(&queue, &event));
    lh_test_check_eq(test, lh_input_event_get_time(&event), 2U);
}

lh_void
input_queue_a_move_folds_into_the_last_move_when_full(lh_test_t *test)
{
    lh_input_event_t storage[2];
    lh_input_queue_t queue;

    lh_input_queue_init(&queue, storage, 2U);
    lh_input_event_t event = key(1U);
    lh_test_require(test, lh_input_queue_push(&queue, &event));
    event = move_to(10, 2U);
    lh_test_require(test, lh_input_queue_push(&queue, &event));
    event = move_to(20, 3U);
    lh_test_check(test, lh_input_queue_push(&queue, &event));
    event = move_to(30, 4U);
    lh_test_check(test, lh_input_queue_push(&queue, &event));
    lh_test_check_eq(test, lh_input_queue_get_dropped(&queue), 0U);
    lh_test_check_eq(test, lh_input_queue_get_count(&queue), 2U);
    lh_test_require(test, lh_input_queue_pop(&queue, &event));
    lh_test_check_eq(test, lh_input_event_get_kind(&event), lh_input_kind_key_down);
    lh_test_require(test, lh_input_queue_pop(&queue, &event));
    lh_test_check_eq(test, lh_input_coord_to_int(lh_input_event_get_x(&event)), 30);
    lh_test_check_eq(test, lh_input_event_get_time(&event), 4U);
}

lh_void
input_queue_a_move_of_another_pointer_does_not_fold(lh_test_t *test)
{
    lh_input_event_t storage[2];
    lh_input_queue_t queue;

    lh_input_queue_init(&queue, storage, 2U);
    lh_input_event_t event = move_to(1, 1U);
    lh_test_require(test, lh_input_queue_push(&queue, &event));
    event = move_to(2, 2U);
    lh_test_require(test, lh_input_queue_push(&queue, &event));
    lh_input_event_init_pointer(&event, lh_input_kind_pointer_move, lh_input_device_kind_touch, 1U,
                                lh_input_button_none, 0, 0, 3U);
    lh_test_check(test, !lh_input_queue_push(&queue, &event));
    lh_test_check_eq(test, lh_input_queue_get_dropped(&queue), 1U);
}

lh_void
input_queue_drain_hands_everything_on_in_order(lh_test_t *test)
{
    lh_input_event_t storage[4];
    lh_input_queue_t queue;
    lh_input_queue_init(&queue, storage, 4U);
    for (lh_tick_t t = 10U; t < 13U; ++t)
    {
        lh_input_event_t event = key(t);
        lh_test_require(test, lh_input_queue_push(&queue, &event));
    }
    times_t seen = {0};
    lh_test_check_eq(test, lh_input_queue_drain(&queue, collect, &seen), 3U);
    lh_test_check_items_eq(test, seen.items, seen.count, lh_tick_t, 10U, 11U, 12U);
    lh_test_check(test, lh_input_queue_is_empty(&queue));
    lh_test_check_eq(test, lh_input_queue_drain(&queue, collect, &seen), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(input_queue, empty_initializer_matches_init),
    lh_test_entry_of(input_queue, pops_in_push_order_across_many_wraps),
    lh_test_entry_of(input_queue, full_ring_uses_every_slot_then_drops_and_counts),
    lh_test_entry_of(input_queue, a_move_folds_into_the_last_move_when_full),
    lh_test_entry_of(input_queue, a_move_of_another_pointer_does_not_fold),
    lh_test_entry_of(input_queue, drain_hands_everything_on_in_order),
};

const lh_test_list_t lh_core_input_queue_tests = lh_test_list_initializer(entries);
