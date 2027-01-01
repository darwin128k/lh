#include <lh/rail/inline.h>
#include <lh/rail/task/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* Records which call ran, in order, and what work received. */
struct job
{
    lh_rail_task_t task;
    lh_test_string_t events;
    lh_ptr local;
};

typedef struct job job_t;

lh_void
job_init(struct job *self)
{
    lh_test_string_clear(&self->events);
    self->local = self;
}

lh_void
on_work(lh_ptr user, lh_ptr local)
{
    struct job *j = (struct job *)user;
    lh_test_string_append_char(&j->events, 'w');
    j->local = local;
}

lh_void
inline_on_complete(lh_ptr user)
{
    struct job *j = (struct job *)user;
    lh_test_string_append_char(&j->events, 'c');
}

lh_void
inline_on_destroy(lh_ptr user)
{
    struct job *j = (struct job *)user;
    lh_test_string_append_char(&j->events, 'd');
}

lh_void
rail_inline_get_executor_is_one_shared_record(lh_test_t *test)
{
    const lh_rail_executor_t *executor = lh_rail_inline_get_executor();
    lh_test_require_ne(test, executor, lh_null);
    lh_test_check_eq(test, executor, lh_rail_inline_get_executor());
    lh_test_check_eq(test, lh_rail_executor_get_accept_cb(executor), lh_rail_inline_try_accept);
    lh_test_check_eq(test, lh_rail_executor_get_context(executor), lh_null);
}

/* Work runs at once on the submitter; complete waits for dispatch. */
lh_void
rail_inline_submit_work_at_once_complete_at_dispatch(lh_test_t *test)
{
    struct job j;
    job_init(&j);
    lh_rail_task_init(&j.task, on_work, inline_on_complete, inline_on_destroy, &j);
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 2U);
    lh_test_require(test,
                    lh_rail_executor_try_submit(lh_rail_inline_get_executor(), &j.task, &mailbox));
    lh_test_check_string_eq(test, j.events, "w");
    lh_test_check_eq(test, j.local, lh_null);
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 1U);
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&mailbox), 1U);
    lh_test_check_string_eq(test, j.events, "wcd");
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 0U);
}

lh_void
rail_inline_submit_full_mailbox_runs_nothing(lh_test_t *test)
{
    struct job j;
    job_init(&j);
    lh_rail_task_init(&j.task, on_work, inline_on_complete, inline_on_destroy, &j);
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 0U);
    lh_test_check(test,
                  !lh_rail_executor_try_submit(lh_rail_inline_get_executor(), &j.task, &mailbox));
    lh_test_check_string_eq(test, j.events, "");
}

/* A complete may submit a follow-up; it is delivered by the next dispatch. */
struct chain
{
    lh_rail_task_t first;
    lh_rail_task_t second;
    lh_rail_mailbox_t *mailbox;
    lh_test_string_t events;
};

typedef struct chain chain_t;

lh_void
chain_work(lh_ptr user, lh_ptr local)
{
    (lh_void) local;
    struct chain *c = (struct chain *)user;
    lh_test_string_append_char(&c->events, 'w');
}

lh_void
chain_complete_first(lh_ptr user)
{
    struct chain *c = (struct chain *)user;
    lh_test_string_append_char(&c->events, '1');
    lh_rail_executor_submit(lh_rail_inline_get_executor(), &c->second, c->mailbox);
}

lh_void
chain_complete_second(lh_ptr user)
{
    struct chain *c = (struct chain *)user;
    lh_test_string_append_char(&c->events, '2');
}

lh_void
rail_inline_submit_follow_up_from_complete(lh_test_t *test)
{
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 2U);
    struct chain c;
    lh_test_string_clear(&c.events);
    c.mailbox = &mailbox;
    lh_rail_task_init(&c.first, chain_work, chain_complete_first, lh_null, &c);
    lh_rail_task_init(&c.second, chain_work, chain_complete_second, lh_null, &c);
    lh_rail_executor_submit(lh_rail_inline_get_executor(), &c.first, &mailbox);
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&mailbox), 1U);
    lh_test_check_string_eq(test, c.events, "w1w");
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&mailbox), 1U);
    lh_test_check_string_eq(test, c.events, "w1w2");
}

lh_void
rail_inline_death_rejects_a_task_without_a_mailbox(lh_test_t *test)
{
    struct job j;
    job_init(&j);
    lh_rail_task_init(&j.task, on_work, lh_null, lh_null, &j);
    lh_test_check_death_of_assert(test, lh_rail_inline_try_accept(lh_null, &j.task));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(rail_inline_get_executor, is_one_shared_record),
    lh_test_entry_of(rail_inline_submit, work_at_once_complete_at_dispatch),
    lh_test_entry_of(rail_inline_submit, full_mailbox_runs_nothing),
    lh_test_entry_of(rail_inline_submit, follow_up_from_complete),
    lh_test_entry_of(rail_inline_death, rejects_a_task_without_a_mailbox),
};

const lh_test_list_t lh_rail_inline_tests = lh_test_list_initializer(entries);
