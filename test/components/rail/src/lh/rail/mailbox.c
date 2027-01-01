#include <string.h>

#include <lh/core/atomic/bool.h>
#include <lh/core/atomic/uint.h>
#include <lh/rail/mailbox.h>
#include <lh/rail/task/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/items.h>
#include <lh/test/list.h>
#include <lh/test/thread.h>

enum
{
    threads_count = 4,
    per_thread = 5000,
    posts_count = threads_count * per_thread,
    places_count = 5
};

/* Records the order of complete / destroy calls across tasks. */
struct log
{
    int events[posts_count];
    lh_usize_t count;
};

typedef struct log log_t;

struct item
{
    lh_rail_task_t task;
    struct log *out;
    int id;
};

typedef struct item item_t;

lh_void
mailbox_no_work(lh_ptr user, lh_ptr local)
{
    (lh_void) user;
    (lh_void) local;
}

lh_void
mailbox_on_complete(lh_ptr user)
{
    struct item *it = (struct item *)user;
    it->out->events[it->out->count++] = it->id;
}

lh_void
mailbox_on_destroy(lh_ptr user)
{
    struct item *it = (struct item *)user;
    it->out->events[it->out->count++] = -it->id;
}

lh_void
make(struct item *it, struct log *out, int id)
{
    it->out = out;
    it->id = id;
    lh_rail_task_init(&it->task, mailbox_no_work, mailbox_on_complete, mailbox_on_destroy, it);
}

lh_void
rail_mailbox_init_starts_empty_with_its_capacity(lh_test_t *test)
{
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 3U);
    lh_test_check_eq(test, lh_rail_mailbox_get_capacity(&mailbox), 3U);
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 0U);
    lh_test_check_eq(test, lh_rail_mailbox_try_take(&mailbox), lh_null);
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&mailbox), 0U);
}

lh_void
rail_mailbox_try_reserve_refuses_past_the_capacity(lh_test_t *test)
{
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 2U);
    lh_test_check(test, lh_rail_mailbox_try_reserve(&mailbox));
    lh_test_check(test, lh_rail_mailbox_try_reserve(&mailbox));
    lh_test_check(test, !lh_rail_mailbox_try_reserve(&mailbox));
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 2U);
    lh_rail_mailbox_release(&mailbox);
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 1U);
    lh_test_check(test, lh_rail_mailbox_try_reserve(&mailbox));
}

lh_void
rail_mailbox_try_reserve_zero_capacity_refuses_everything(lh_test_t *test)
{
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 0U);
    lh_test_check(test, !lh_rail_mailbox_try_reserve(&mailbox));
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 0U);
}

/* Many threads fight for a few places: never more than the capacity taken. */
struct fight
{
    lh_rail_mailbox_t mailbox;
    lh_atomic_uint_t held;
    lh_atomic_bool_t passed;
};

typedef struct fight fight_t;

lh_void
fight_for_a_place(lh_ptr context)
{
    struct fight *f = (struct fight *)context;
    for (int i = 0; i < 20000; ++i)
    {
        if (!lh_rail_mailbox_try_reserve(&f->mailbox))
        {
            continue;
        }
        if (lh_atomic_uint_fetch_add_acq_rel(&f->held, 1U) + 1U > places_count)
        {
            lh_atomic_bool_set_release(&f->passed, lh_bool_true);
        }
        lh_atomic_uint_fetch_sub_acq_rel(&f->held, 1U);
        lh_rail_mailbox_release(&f->mailbox);
    }
}

lh_void
rail_mailbox_try_reserve_exact_under_contention(lh_test_t *test)
{
    struct fight f;
    lh_rail_mailbox_init(&f.mailbox, places_count);
    lh_atomic_uint_set_release(&f.held, 0U);
    lh_atomic_bool_set_release(&f.passed, lh_bool_false);
    lh_test_thread_t threads[threads_count];
    for (int t = 0; t < threads_count; ++t)
    {
        lh_test_thread_start(&threads[t], fight_for_a_place, &f);
    }
    for (int t = 0; t < threads_count; ++t)
    {
        lh_test_thread_join(&threads[t]);
    }
    lh_test_check(test, !lh_atomic_bool_get_acquire(&f.passed));
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&f.mailbox), 0U);
}

lh_void
rail_mailbox_dispatch_delivers_complete_then_destroy_in_post_order(lh_test_t *test)
{
    static struct log out;
    out.count = 0;
    struct item a;
    make(&a, &out, 1);
    struct item b;
    make(&b, &out, 2);
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 4U);
    lh_test_require(test, lh_rail_mailbox_try_reserve(&mailbox));
    lh_test_require(test, lh_rail_mailbox_try_reserve(&mailbox));
    lh_rail_mailbox_post(&mailbox, &a.task);
    lh_rail_mailbox_post(&mailbox, &b.task);
    lh_test_check_eq(test, out.count, 0U); /* nothing behind the owner's back */
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&mailbox), 2U);
    lh_test_check_items_eq(test, out.events, out.count, int, 1, -1, 2, -2);
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 0U);
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&mailbox), 0U);
}

lh_void
rail_mailbox_deliver_cancelled_task_gets_destroy_only(lh_test_t *test)
{
    static struct log out;
    out.count = 0;
    struct item a;
    make(&a, &out, 7);
    lh_rail_task_set_cancelled(&a.task, lh_bool_true);
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 1U);
    lh_test_require(test, lh_rail_mailbox_try_reserve(&mailbox));
    lh_rail_mailbox_post(&mailbox, &a.task);
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&mailbox), 1U);
    lh_test_check_items_eq(test, out.events, out.count, int, -7);
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 0U);
}

lh_void
rail_mailbox_dispatch_stops_when_none_is_ready(lh_test_t *test)
{
    static struct log out;
    out.count = 0;
    struct item a;
    make(&a, &out, 1);
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 4U);
    lh_test_require(test, lh_rail_mailbox_try_reserve(&mailbox));
    lh_test_require(test, lh_rail_mailbox_try_reserve(&mailbox)); /* a task still running */
    lh_rail_mailbox_post(&mailbox, &a.task);
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&mailbox), 1U);
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 1U);
}

/* A complete that posts again waits for the next dispatch. */
struct again
{
    lh_rail_task_t task;
    lh_rail_mailbox_t *mailbox;
    int completes;
};

typedef struct again again_t;

lh_void
post_again(lh_ptr user)
{
    struct again *a = (struct again *)user;
    ++a->completes;
    if (lh_rail_mailbox_try_reserve(a->mailbox))
    {
        lh_rail_mailbox_post(a->mailbox, &a->task);
    }
}

lh_void
rail_mailbox_dispatch_bounded_by_the_places_taken_when_it_began(lh_test_t *test)
{
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 4U);
    struct again a;
    a.mailbox = &mailbox;
    a.completes = 0;
    lh_rail_task_init(&a.task, mailbox_no_work, post_again, lh_null, &a);
    lh_test_require(test, lh_rail_mailbox_try_reserve(&mailbox));
    lh_rail_mailbox_post(&mailbox, &a.task);
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&mailbox), 1U);
    lh_test_check_eq(test, a.completes, 1);
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&mailbox), 1U);
    lh_test_check_eq(test, a.completes, 2);
}

/* Posts from several threads all reach the owner once. */
struct poster
{
    lh_rail_mailbox_t *mailbox;
    struct item *items;
    /* Places refused although there is one for every task. */
    lh_usize_t refused;
};

typedef struct poster poster_t;

lh_void
post_all(lh_ptr context)
{
    struct poster *p = (struct poster *)context;
    for (int i = 0; i < per_thread; ++i)
    {
        p->refused += lh_rail_mailbox_try_reserve(p->mailbox) ? 0U : 1U;
        lh_rail_mailbox_post(p->mailbox, &p->items[i].task);
    }
}

lh_void
rail_mailbox_post_from_many_threads(lh_test_t *test)
{
    static struct item items[posts_count];
    static struct log out;
    out.count = 0;
    for (int i = 0; i < posts_count; ++i)
    {
        make(&items[i], &out, i + 1);
        lh_rail_task_set_destroy_cb(&items[i].task, lh_null);
    }
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, posts_count);
    struct poster posters[threads_count];
    lh_test_thread_t threads[threads_count];
    for (int t = 0; t < threads_count; ++t)
    {
        posters[t].mailbox = &mailbox;
        posters[t].items = &items[t * per_thread];
        posters[t].refused = 0U;
        lh_test_thread_start(&threads[t], post_all, &posters[t]);
    }
    unsigned delivered = 0U;
    while (delivered < (unsigned)posts_count)
    {
        delivered += lh_rail_mailbox_dispatch(&mailbox);
        lh_test_thread_yield();
    }
    for (int t = 0; t < threads_count; ++t)
    {
        lh_test_thread_join(&threads[t]);
        lh_test_check_eq(test, posters[t].refused, 0U);
    }
    static lh_bool_t seen[posts_count + 1];
    memset(seen, 0, sizeof(seen));
    lh_bool_t twice = lh_bool_false;
    for (lh_usize_t i = 0; i < out.count; ++i)
    {
        twice = twice || seen[out.events[i]];
        seen[out.events[i]] = lh_bool_true;
    }
    lh_test_check(test, !twice);
    lh_test_check_eq(test, out.count, (lh_usize_t)posts_count);
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 0U);
}

lh_void
rail_mailbox_death_rejects_null_mailbox(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_rail_mailbox_try_reserve(lh_null));
    lh_test_check_death_of_assert(test, lh_rail_mailbox_dispatch(lh_null));
    lh_test_check_death_of_assert(test, lh_rail_mailbox_get_used_count(lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(rail_mailbox_init, starts_empty_with_its_capacity),
    lh_test_entry_of(rail_mailbox_try_reserve, refuses_past_the_capacity),
    lh_test_entry_of(rail_mailbox_try_reserve, zero_capacity_refuses_everything),
    lh_test_entry_of(rail_mailbox_try_reserve, exact_under_contention),
    lh_test_entry_of(rail_mailbox_dispatch, delivers_complete_then_destroy_in_post_order),
    lh_test_entry_of(rail_mailbox_deliver, cancelled_task_gets_destroy_only),
    lh_test_entry_of(rail_mailbox_dispatch, stops_when_none_is_ready),
    lh_test_entry_of(rail_mailbox_dispatch, bounded_by_the_places_taken_when_it_began),
    lh_test_entry_of(rail_mailbox_post, from_many_threads),
    lh_test_entry_of(rail_mailbox_death, rejects_null_mailbox),
};

const lh_test_list_t lh_rail_mailbox_tests = lh_test_list_initializer(entries);
