/**
 * @file bus.c
 * @brief The event bus modules talk through: names, subscribers, removal while it publishes.
 */

#include <lh/core/runtime/allocator.h>
#include <lh/core/size/limits.h>
#include <lh/os/module/event/bus.h>
#include <lh/test/alloc/meter.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* How many names make the table of the bus grow. */
enum
{
    names_count = 1000
};

/* What the subscribers of one test share: the order they ran in, the bus and two
   subscriptions or events a subscriber may act on. */
struct scene
{
    lh_test_t *test;
    lh_os_module_event_bus_t bus;
    lh_test_string_t trace;
    lh_os_module_event_id_t event;
    lh_os_module_event_id_t nested;
    lh_os_module_event_subscription_t *self;
    lh_os_module_event_subscription_t *next;
    int disposed;
    int value;
};

lh_void
bus_scene_init(struct scene *self, lh_test_t *test)
{
    *self = (struct scene){0};
    self->test = test;
    lh_os_module_event_bus_init(&self->bus);
}

lh_void
bus_scene_deinit(struct scene *self)
{
    lh_os_module_event_bus_deinit(&self->bus);
}

/* Names `prefix0`, `prefix1` and so on, each of them registered. */
lh_void
register_names(lh_test_t *test, lh_os_module_event_bus_t *bus, const char *prefix,
               lh_os_module_event_id_t taken)
{
    for (int i = 0; i < names_count; ++i)
    {
        lh_test_string_t name = lh_test_string_from(prefix);

        lh_test_string_append_number(&name, i);
        lh_test_check_ne(test, lh_os_module_event_bus_get_id(bus, name.data), taken);
    }
}

/* ── subscribers ─────────────────────────────────────────────────────────── */

/* Counts its calls in the int it is given, and lets the event go on. */
lh_os_module_event_result_t
bus_count_call(const lh_char_t *name, lh_ptr payload, lh_ptr context)
{
    int *calls = context;

    (lh_void) name;
    (lh_void) payload;
    ++*calls;
    return lh_os_module_event_result_continue;
}

lh_os_module_event_result_t
count_and_stop(const lh_char_t *name, lh_ptr payload, lh_ptr context)
{
    bus_count_call(name, payload, context);
    return lh_os_module_event_result_stop;
}

lh_os_module_event_result_t
count_and_handle(const lh_char_t *name, lh_ptr payload, lh_ptr context)
{
    bus_count_call(name, payload, context);
    return lh_os_module_event_result_handled;
}

/* Counts in the int it is given that the subscription is gone. */
lh_void
count_dispose(lh_ptr context)
{
    int *disposed = context;

    ++*disposed;
}

lh_os_module_event_result_t
raise_payload(const lh_char_t *name, lh_ptr payload, lh_ptr context)
{
    struct scene *scene = context;

    lh_test_check_text_eq(scene->test, name, "test.query");
    lh_test_check_eq(scene->test, payload, &scene->value);
    ++*(int *)payload;
    lh_test_string_append(&scene->trace, "a");
    return lh_os_module_event_result_handled;
}

lh_os_module_event_result_t
read_payload(const lh_char_t *name, lh_ptr payload, lh_ptr context)
{
    struct scene *scene = context;

    (lh_void) name;
    lh_test_check_eq(scene->test, *(int *)payload, 4);
    lh_test_string_append(&scene->trace, "b");
    return lh_os_module_event_result_continue;
}

lh_os_module_event_result_t
look_from_nested(const lh_char_t *name, lh_ptr payload, lh_ptr context)
{
    struct scene *scene = context;

    (lh_void) name;
    (lh_void) payload;
    lh_test_check_eq(scene->test, scene->disposed, 0);
    lh_test_check_eq(scene->test, lh_os_module_event_bus_get_depth(&scene->bus), 2U);
    return lh_os_module_event_result_continue;
}

lh_os_module_event_result_t
remove_self_and_next(const lh_char_t *name, lh_ptr payload, lh_ptr context)
{
    struct scene *scene = context;

    (lh_void) name;
    (lh_void) payload;
    ++scene->value;
    lh_os_module_event_bus_remove(&scene->bus, scene->self);
    lh_os_module_event_bus_remove(&scene->bus, scene->self);
    lh_os_module_event_bus_remove(&scene->bus, scene->next);
    lh_test_check_eq(scene->test,
                     lh_os_module_event_bus_publish(&scene->bus, scene->nested, lh_null),
                     lh_os_module_event_result_continue);
    lh_test_check_eq(scene->test, scene->disposed, 0);
    return lh_os_module_event_result_continue;
}

lh_os_module_event_result_t
added_later(const lh_char_t *name, lh_ptr payload, lh_ptr context)
{
    struct scene *scene = context;

    (lh_void) name;
    (lh_void) payload;
    lh_test_string_append(&scene->trace, "b");
    return lh_os_module_event_result_handled;
}

lh_os_module_event_result_t
grow_and_subscribe(const lh_char_t *name, lh_ptr payload, lh_ptr context)
{
    struct scene *scene = context;

    (lh_void) payload;
    lh_test_string_append(&scene->trace, "a");
    register_names(scene->test, &scene->bus, "extra.", 0U);
    /* The name outlives the growth of the table it is in. */
    lh_test_check_text_eq(scene->test, name, "test.growth");
    lh_os_module_event_bus_subscribe(&scene->bus, scene->event, lh_null, added_later, scene,
                                     lh_null);
    return lh_os_module_event_result_continue;
}

lh_os_module_event_result_t
drop_owner_and_clear(const lh_char_t *name, lh_ptr payload, lh_ptr context)
{
    struct scene *scene = context;

    (lh_void) name;
    (lh_void) payload;
    ++scene->value;
    lh_os_module_event_bus_drop_owner(&scene->bus, scene);
    lh_test_check_eq(scene->test,
                     lh_os_module_event_bus_publish(&scene->bus, scene->event, lh_null),
                     lh_os_module_event_result_continue);
    lh_os_module_event_bus_clear(&scene->bus);
    return lh_os_module_event_result_handled;
}

/* ── names ───────────────────────────────────────────────────────────────── */

lh_void
event_bus_registry_owns_names_and_preserves_ids_across_clear_and_growth(lh_test_t *test)
{
    char name[] = "test.first";
    lh_os_module_event_bus_t bus;

    lh_os_module_event_bus_init(&bus);
    const lh_os_module_event_id_t first = lh_os_module_event_bus_get_id(&bus, name);
    name[0] = 'X';
    lh_test_check_ne(test, first, 0U);
    lh_test_check_eq(test, lh_os_module_event_bus_get_id(&bus, "test.first"), first);
    const lh_os_module_event_entry_t *entry = lh_os_module_event_bus_get_entry(&bus, first);
    register_names(test, &bus, "test.", first);
    lh_test_check_eq(test, lh_os_module_event_bus_get_entry(&bus, first), entry);
    lh_test_check_text_eq(test, lh_os_module_event_entry_get_name(entry), "test.first");
    lh_os_module_event_bus_clear(&bus);
    lh_test_check_eq(test, lh_os_module_event_bus_find_id(&bus, "test.first"), first);
    lh_test_check_eq(test, lh_os_module_event_bus_find_id(&bus, "test.unknown"), 0U);
    lh_test_check_eq(test, lh_os_module_event_bus_try_get_id(&bus, ""), 0U);
    lh_test_check_eq(test, lh_os_module_event_bus_try_get_id(&bus, lh_null), 0U);
    lh_test_check_eq(test, lh_os_module_event_bus_get_entry(&bus, 0U), lh_null);
    lh_test_check_eq(test, lh_os_module_event_bus_get_entry(&bus, LH_USIZE_T_MAX), lh_null);
    lh_os_module_event_bus_deinit(&bus);
}

/* ── publishing ──────────────────────────────────────────────────────────── */

lh_void
event_bus_publishes_only_matching_event_in_order_and_shares_query_payload(lh_test_t *test)
{
    struct scene scene;
    int unrelated = 0;

    bus_scene_init(&scene, test);
    scene.value = 3;
    scene.event = lh_os_module_event_bus_get_id(&scene.bus, "test.query");
    const lh_os_module_event_id_t other = lh_os_module_event_bus_get_id(&scene.bus, "test.other");

    lh_os_module_event_bus_subscribe(&scene.bus, scene.event, lh_null, raise_payload, &scene,
                                     lh_null);
    lh_os_module_event_bus_subscribe(&scene.bus, other, lh_null, count_and_stop, &unrelated,
                                     lh_null);
    lh_os_module_event_bus_subscribe(&scene.bus, scene.event, lh_null, read_payload, &scene,
                                     lh_null);
    lh_test_check_eq(test, lh_os_module_event_bus_publish(&scene.bus, scene.event, &scene.value),
                     lh_os_module_event_result_handled);
    lh_test_check_string_eq(test, scene.trace, "ab");
    lh_test_check_eq(test, unrelated, 0);
    lh_test_check_eq(test, lh_os_module_event_bus_publish(&scene.bus, 0U, lh_null),
                     lh_os_module_event_result_continue);
    lh_test_check_eq(test, lh_os_module_event_bus_publish(&scene.bus, LH_USIZE_T_MAX, lh_null),
                     lh_os_module_event_result_continue);
    bus_scene_deinit(&scene);
}

lh_void
event_bus_stop_prevents_later_callbacks_and_duplicate_insertions_are_distinct(lh_test_t *test)
{
    lh_os_module_event_bus_t bus;
    int calls = 0;

    lh_os_module_event_bus_init(&bus);
    const lh_os_module_event_id_t event = lh_os_module_event_bus_get_id(&bus, "test.stop");
    const lh_os_module_event_subscription_t *first =
        lh_os_module_event_bus_subscribe(&bus, event, lh_null, count_and_stop, &calls, lh_null);
    const lh_os_module_event_subscription_t *second =
        lh_os_module_event_bus_subscribe(&bus, event, lh_null, count_and_stop, &calls, lh_null);

    lh_test_check_ne(test, first, second);
    lh_test_check_eq(test, lh_os_module_event_bus_get_count(&bus), 2U);
    lh_test_check_eq(test, lh_os_module_event_bus_publish(&bus, event, lh_null),
                     lh_os_module_event_result_stop);
    lh_test_check_eq(test, calls, 1);
    lh_os_module_event_bus_deinit(&bus);
}

lh_void
event_bus_self_and_next_removal_are_immediate_and_disposal_waits_for_outermost_publish(
    lh_test_t *test)
{
    struct scene scene;

    bus_scene_init(&scene, test);
    scene.event = lh_os_module_event_bus_get_id(&scene.bus, "test.remove");
    scene.nested = lh_os_module_event_bus_get_id(&scene.bus, "test.nested");
    scene.self = lh_os_module_event_bus_subscribe(&scene.bus, scene.event, lh_null,
                                                  remove_self_and_next, &scene, lh_null);
    /* The next one would count its call where it counts its disposal: one in all. */
    scene.next = lh_os_module_event_bus_subscribe(&scene.bus, scene.event, lh_null, bus_count_call,
                                                  &scene.disposed, count_dispose);
    lh_os_module_event_bus_subscribe(&scene.bus, scene.nested, lh_null, look_from_nested, &scene,
                                     lh_null);
    lh_test_check_eq(test, lh_os_module_event_bus_publish(&scene.bus, scene.event, lh_null),
                     lh_os_module_event_result_continue);
    lh_test_check_eq(test, scene.disposed, 1);
    lh_test_check_eq(test, scene.value, 1);
    lh_test_check_eq(test, lh_os_module_event_bus_get_count(&scene.bus), 1U);
    lh_test_check_eq(test, lh_os_module_event_bus_get_depth(&scene.bus), 0U);
    bus_scene_deinit(&scene);
}

lh_void
event_bus_nested_registration_growth_and_new_subscription_join_current_delivery(lh_test_t *test)
{
    struct scene scene;

    bus_scene_init(&scene, test);
    scene.event = lh_os_module_event_bus_get_id(&scene.bus, "test.growth");
    lh_os_module_event_bus_subscribe(&scene.bus, scene.event, lh_null, grow_and_subscribe, &scene,
                                     lh_null);
    lh_test_check_eq(test, lh_os_module_event_bus_publish(&scene.bus, scene.event, lh_null),
                     lh_os_module_event_result_handled);
    lh_test_check_string_eq(test, scene.trace, "ab");
    bus_scene_deinit(&scene);
}

lh_void
event_bus_owner_drop_and_clear_inside_callback_skip_remaining_subscribers(lh_test_t *test)
{
    struct scene scene;
    int never = 0;

    bus_scene_init(&scene, test);
    scene.event = lh_os_module_event_bus_get_id(&scene.bus, "test.owner");
    const lh_os_module_event_id_t other = lh_os_module_event_bus_get_id(&scene.bus, "test.other");

    lh_os_module_event_bus_subscribe(&scene.bus, scene.event, &scene, drop_owner_and_clear, &scene,
                                     lh_null);
    lh_os_module_event_bus_subscribe(&scene.bus, scene.event, &scene, bus_count_call, &never,
                                     lh_null);
    lh_os_module_event_bus_subscribe(&scene.bus, other, lh_null, bus_count_call, &never, lh_null);
    lh_test_check_eq(test, lh_os_module_event_bus_publish(&scene.bus, scene.event, lh_null),
                     lh_os_module_event_result_handled);
    lh_test_check_eq(test, scene.value, 1);
    lh_test_check_eq(test, never, 0);
    lh_test_check_eq(test, lh_os_module_event_bus_get_count(&scene.bus), 0U);
    lh_test_check_eq(test, lh_os_module_event_bus_get_id(&scene.bus, "test.owner"), scene.event);
    bus_scene_deinit(&scene);
}

/* ── failures ────────────────────────────────────────────────────────────── */

lh_void
event_bus_failed_registration_and_subscription_preserve_existing_state(lh_test_t *test)
{
    lh_os_module_event_bus_t bus;
    lh_memory_allocator_t saved;
    int calls = 0;

    lh_os_module_event_bus_init(&bus);
    const lh_os_module_event_id_t event = lh_os_module_event_bus_get_id(&bus, "test.live");
    lh_os_module_event_bus_subscribe(&bus, event, lh_null, count_and_handle, &calls, lh_null);

    lh_memory_allocator_assign(&saved, lh_runtime_allocator_get());
    lh_memory_allocator_set_alloc_cb(lh_runtime_allocator_get_mut(), lh_null);
    const lh_os_module_event_id_t again = lh_os_module_event_bus_try_get_id(&bus, "test.live");
    const lh_os_module_event_id_t failed = lh_os_module_event_bus_try_get_id(&bus, "test.failed");
    const lh_os_module_event_subscription_t *no_memory = lh_os_module_event_bus_try_subscribe(
        &bus, event, lh_null, count_and_handle, &calls, lh_null);
    const lh_os_module_event_subscription_t *no_event =
        lh_os_module_event_bus_try_subscribe(&bus, 0U, lh_null, count_and_handle, &calls, lh_null);
    const lh_os_module_event_subscription_t *no_callback =
        lh_os_module_event_bus_try_subscribe(&bus, event, lh_null, lh_null, &calls, lh_null);
    const lh_os_module_event_result_t result = lh_os_module_event_bus_publish(&bus, event, lh_null);
    lh_memory_allocator_assign(lh_runtime_allocator_get_mut(), &saved);

    lh_test_check_eq(test, again, event);
    lh_test_check_eq(test, failed, 0U);
    lh_test_check_eq(test, no_memory, lh_null);
    lh_test_check_eq(test, no_event, lh_null);
    lh_test_check_eq(test, no_callback, lh_null);
    lh_test_check_eq(test, result, lh_os_module_event_result_handled);
    lh_test_check_eq(test, lh_os_module_event_bus_get_count(&bus), 1U);
    lh_test_check_eq(test, lh_os_module_event_bus_find_id(&bus, "test.failed"), 0U);
    lh_os_module_event_bus_deinit(&bus);
}

lh_void
event_bus_checked_forms_report_failures(lh_test_t *test)
{
    lh_os_module_event_bus_t bus;

    lh_os_module_event_bus_init(&bus);
    lh_test_check_death(test, lh_os_module_event_bus_get_id(&bus, lh_null));
    lh_test_check_death(
        test, lh_os_module_event_bus_subscribe(&bus, 0U, lh_null, lh_null, lh_null, lh_null));
    lh_os_module_event_bus_deinit(&bus);
}

lh_void
event_bus_cached_ids_retry_failures_and_survive_subscription_clear(lh_test_t *test)
{
    lh_os_module_event_bus_t bus;
    lh_os_module_event_id_t cached = 0U;
    lh_os_module_event_id_t invalid = 0U;

    lh_os_module_event_bus_init(&bus);
    lh_test_check_eq(test, lh_os_module_event_bus_try_get_cached_id(&bus, &cached, lh_null), 0U);
    lh_test_check_ne(test, lh_os_module_event_bus_try_get_cached_id(&bus, &cached, "test.cached"),
                     0U);
    const lh_os_module_event_id_t original = cached;
    lh_test_check_eq(test, lh_os_module_event_bus_get_cached_id(&bus, &cached, "test.cached"),
                     original);
    lh_test_check_death(test, lh_os_module_event_bus_get_cached_id(&bus, &invalid, lh_null));
    lh_os_module_event_bus_clear(&bus);
    lh_test_check_eq(test, lh_os_module_event_bus_try_get_cached_id(&bus, &cached, "test.cached"),
                     original);
    lh_test_check_eq(test, lh_os_module_event_bus_find_id(&bus, "test.cached"), original);
    lh_os_module_event_bus_deinit(&bus);
}

lh_void
event_bus_entry_owns_its_name_and_checked_constructor_reports_failure(lh_test_t *test)
{
    char name[] = "entry";
    lh_str_view_t view;
    lh_str_view_t empty;

    lh_str_view_init_by_size(&view, name, 5U);
    lh_os_module_event_entry_t *entry = lh_os_module_event_entry_create(view);
    name[0] = 'X';
    lh_test_check_text_eq(test, lh_os_module_event_entry_get_name(entry), "entry");
    lh_test_check_eq(test, lh_os_module_event_entry_get_length(entry), 5U);
    lh_test_check(test, lh_list_is_empty(lh_os_module_event_entry_get_subscriptions(entry)));
    lh_os_module_event_entry_destroy(entry);
    lh_str_view_init_empty(&empty);
    lh_test_check_eq(test, lh_os_module_event_entry_try_create(empty), lh_null);
    lh_test_check_death(test, lh_os_module_event_entry_create(empty));
}

lh_void
event_bus_every_registration_allocation_failure_rolls_back_and_can_be_retried(lh_test_t *test)
{
    for (lh_usize_t failure = 0; failure < 3U; ++failure)
    {
        lh_test_alloc_meter_t memory;
        int disposed = 0;
        lh_os_module_event_bus_t bus;

        lh_test_at(test, failure);
        lh_test_alloc_meter_init(&memory);
        memory.left = failure;
        lh_os_module_event_bus_init(&bus);
        lh_test_check_eq(test, lh_os_module_event_bus_try_get_id(&bus, "test.retry"), 0U);
        lh_test_check_eq(test, lh_os_module_event_bus_find_id(&bus, "test.retry"), 0U);
        lh_test_check_eq(test, memory.taken, memory.returned);

        memory.left = 100U;
        const lh_os_module_event_id_t event = lh_os_module_event_bus_try_get_id(&bus, "test.retry");
        lh_test_check_ne(test, event, 0U);

        memory.left = 0U;
        lh_test_check_eq(test,
                         lh_os_module_event_bus_try_subscribe(&bus, event, lh_null, bus_count_call,
                                                              &disposed, count_dispose),
                         lh_null);
        lh_test_check_eq(test, disposed, 0);
        lh_os_module_event_bus_deinit(&bus);
        lh_test_check_eq(test, memory.taken, memory.returned);
        lh_test_alloc_meter_deinit(&memory);
    }
}

/* ── finding a subscription ──────────────────────────────────────────────── */

lh_bool_t
is_same_context(lh_ptr context, lh_ptr key)
{
    return context == key ? lh_bool_true : lh_bool_false;
}

lh_void
event_bus_finds_only_live_records_matching_owner_and_context(lh_test_t *test)
{
    lh_os_module_event_bus_t bus;
    int owner = 0;
    int other = 0;
    int calls = 0;

    lh_os_module_event_bus_init(&bus);
    const lh_os_module_event_id_t event = lh_os_module_event_bus_get_id(&bus, "test.find");
    lh_os_module_event_subscription_t *first =
        lh_os_module_event_bus_subscribe(&bus, event, &owner, bus_count_call, &calls, lh_null);
    const lh_os_module_event_subscription_t *second =
        lh_os_module_event_bus_subscribe(&bus, event, &other, bus_count_call, &calls, lh_null);

    lh_test_check_eq(
        test,
        lh_os_module_event_bus_find_subscription(&bus, event, &owner, is_same_context, &calls),
        first);
    lh_test_check_eq(
        test, lh_os_module_event_bus_find_subscription(&bus, event, &other, lh_null, lh_null),
        second);
    lh_test_check_eq(
        test,
        lh_os_module_event_bus_find_subscription(&bus, event, &owner, is_same_context, &other),
        lh_null);
    lh_os_module_event_bus_remove(&bus, first);
    lh_test_check_eq(
        test, lh_os_module_event_bus_find_subscription(&bus, event, &owner, lh_null, lh_null),
        lh_null);
    lh_test_check_eq(test,
                     lh_os_module_event_bus_find_subscription(&bus, 0U, &other, lh_null, lh_null),
                     lh_null);
    lh_os_module_event_bus_deinit(&bus);
}

lh_void
event_bus_subscribe_once_returns_the_record_made_with_the_same_owner_callback_and_context(
    lh_test_t *test)
{
    lh_os_module_event_bus_t bus;
    int owner = 0;
    int calls = 0;
    int other = 0;

    lh_os_module_event_bus_init(&bus);
    const lh_os_module_event_id_t event = lh_os_module_event_bus_get_id(&bus, "test.once");
    const lh_os_module_event_subscription_t *first =
        lh_os_module_event_bus_try_subscribe_once(&bus, event, &owner, bus_count_call, &calls);

    lh_test_require_ne(test, first, lh_null);
    /* Asking again is the same subscription. */
    lh_test_check_eq(
        test,
        lh_os_module_event_bus_try_subscribe_once(&bus, event, &owner, bus_count_call, &calls),
        first);
    lh_test_check_eq(test, lh_os_module_event_bus_get_count(&bus), 1U);
    /* Another context is another subscription, and so is another owner. */
    lh_test_check_ne(
        test,
        lh_os_module_event_bus_try_subscribe_once(&bus, event, &owner, bus_count_call, &other),
        first);
    lh_test_check_ne(
        test,
        lh_os_module_event_bus_try_subscribe_once(&bus, event, lh_null, bus_count_call, &calls),
        first);
    lh_test_check_eq(test, lh_os_module_event_bus_get_count(&bus), 3U);

    lh_test_check_eq(test,
                     lh_os_module_event_bus_find_exact(&bus, event, &owner, bus_count_call, &calls),
                     first);
    lh_test_check(test,
                  lh_os_module_event_bus_remove_exact(&bus, event, &owner, bus_count_call, &calls));
    lh_test_check(
        test, !lh_os_module_event_bus_remove_exact(&bus, event, &owner, bus_count_call, &calls));
    lh_test_check_eq(test,
                     lh_os_module_event_bus_find_exact(&bus, event, &owner, bus_count_call, &calls),
                     lh_null);
    lh_test_check_eq(test, lh_os_module_event_bus_publish(&bus, event, lh_null),
                     lh_os_module_event_result_continue);
    /* The subscription without an owner still runs. */
    lh_test_check_eq(test, calls, 1);
    lh_test_check_eq(
        test, lh_os_module_event_bus_try_subscribe_once(&bus, 0U, &owner, bus_count_call, &calls),
        lh_null);
    lh_test_check_eq(
        test, lh_os_module_event_bus_try_subscribe_once(&bus, event, &owner, lh_null, &calls),
        lh_null);
    lh_os_module_event_bus_deinit(&bus);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(event_bus, registry_owns_names_and_preserves_ids_across_clear_and_growth),
    lh_test_entry_of(event_bus, publishes_only_matching_event_in_order_and_shares_query_payload),
    lh_test_entry_of(event_bus,
                     stop_prevents_later_callbacks_and_duplicate_insertions_are_distinct),
    lh_test_entry_of(event_bus,
                     self_and_next_removal_are_immediate_and_disposal_waits_for_outermost_publish),
    lh_test_entry_of(event_bus,
                     nested_registration_growth_and_new_subscription_join_current_delivery),
    lh_test_entry_of(event_bus, owner_drop_and_clear_inside_callback_skip_remaining_subscribers),
    lh_test_entry_of(event_bus, failed_registration_and_subscription_preserve_existing_state),
    lh_test_entry_of(event_bus, checked_forms_report_failures),
    lh_test_entry_of(event_bus, cached_ids_retry_failures_and_survive_subscription_clear),
    lh_test_entry_of(event_bus, entry_owns_its_name_and_checked_constructor_reports_failure),
    lh_test_entry_of(event_bus,
                     every_registration_allocation_failure_rolls_back_and_can_be_retried),
    lh_test_entry_of(event_bus, finds_only_live_records_matching_owner_and_context),
    lh_test_entry_of(
        event_bus, subscribe_once_returns_the_record_made_with_the_same_owner_callback_and_context),
};

const lh_test_list_t lh_os_module_event_bus_tests = lh_test_list_initializer(entries);
