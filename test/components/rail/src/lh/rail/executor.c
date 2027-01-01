#include <lh/rail/executor.h>
#include <lh/rail/executor/initializer.h>
#include <lh/rail/task/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

/* A test executor: remembers what it was handed, takes or refuses on demand. */
struct fake
{
    lh_bool_t take;
    int calls;
    lh_rail_task_t *last;
};

typedef struct fake fake_t;

lh_void
fake_init(fake_t *self)
{
    const fake_t zero = {0};

    *self = zero;
    self->take = lh_bool_true;
}

lh_bool_t
fake_accept(lh_ptr context, lh_rail_task_t *task)
{
    fake_t *f = (fake_t *)context;
    ++f->calls;
    f->last = task;
    return f->take ? lh_bool_true : lh_bool_false;
}

lh_void
executor_no_work(lh_ptr user, lh_ptr local)
{
    (lh_void) user;
    (lh_void) local;
}

lh_void
rail_executor_initializer_holds_the_call_and_its_state(lh_test_t *test)
{
    fake_t f;

    fake_init(&f);
    lh_rail_executor_t executor = lh_rail_executor_initializer(fake_accept, &f);
    lh_test_check_eq(test, lh_rail_executor_get_accept_cb(&executor), fake_accept);
    lh_test_check_eq(test, lh_rail_executor_get_context(&executor), &f);
}

lh_void
rail_executor_init_fills_both_fields(lh_test_t *test)
{
    fake_t f;

    fake_init(&f);
    lh_rail_executor_t executor;
    lh_rail_executor_init(&executor, fake_accept, &f);
    lh_test_check_eq(test, lh_rail_executor_get_accept_cb(&executor), fake_accept);
    lh_test_check_eq(test, lh_rail_executor_get_context(&executor), &f);
    lh_rail_executor_set_context(&executor, lh_null);
    lh_test_check_eq(test, lh_rail_executor_get_context(&executor), lh_null);
    lh_rail_executor_set_accept_cb(&executor, lh_null);
    lh_test_check_eq(test, lh_rail_executor_get_accept_cb(&executor), lh_null);
}

lh_void
rail_executor_try_accept_hands_over_with_the_context(lh_test_t *test)
{
    fake_t f;

    fake_init(&f);
    lh_rail_executor_t executor = lh_rail_executor_initializer(fake_accept, &f);
    lh_rail_task_t task = lh_rail_task_initializer(executor_no_work, lh_null, lh_null, lh_null);
    lh_test_check(test, lh_rail_executor_try_accept(&executor, &task));
    lh_test_check_eq(test, f.last, &task);
    f.take = lh_bool_false;
    lh_test_check(test, !lh_rail_executor_try_accept(&executor, &task));
}

lh_void
rail_executor_try_submit_takes_a_place_and_names_the_mailbox(lh_test_t *test)
{
    fake_t f;

    fake_init(&f);
    lh_rail_executor_t executor = lh_rail_executor_initializer(fake_accept, &f);
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 1U);
    lh_rail_task_t task = lh_rail_task_initializer(executor_no_work, lh_null, lh_null, lh_null);
    lh_test_check(test, lh_rail_executor_try_submit(&executor, &task, &mailbox));
    lh_test_check_eq(test, f.last, &task);
    lh_test_check_eq(test, lh_rail_task_get_mailbox(&task), &mailbox);
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 1U);
}

lh_void
rail_executor_try_submit_full_mailbox_refuses_before_the_executor(lh_test_t *test)
{
    fake_t f;

    fake_init(&f);
    lh_rail_executor_t executor = lh_rail_executor_initializer(fake_accept, &f);
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 0U);
    lh_rail_task_t task = lh_rail_task_initializer(executor_no_work, lh_null, lh_null, lh_null);
    lh_test_check(test, !lh_rail_executor_try_submit(&executor, &task, &mailbox));
    lh_test_check_eq(test, f.calls, 0);
    lh_test_check_eq(test, lh_rail_task_get_mailbox(&task), lh_null);
}

lh_void
rail_executor_try_submit_refusal_gives_the_place_back(lh_test_t *test)
{
    fake_t f;

    fake_init(&f);
    f.take = lh_bool_false;
    lh_rail_executor_t executor = lh_rail_executor_initializer(fake_accept, &f);
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 1U);
    lh_rail_task_t task = lh_rail_task_initializer(executor_no_work, lh_null, lh_null, lh_null);
    lh_test_check(test, !lh_rail_executor_try_submit(&executor, &task, &mailbox));
    lh_test_check_eq(test, f.calls, 1);
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&mailbox), 0U);
}

lh_void
rail_executor_submit_accepted_task_passes_the_check(lh_test_t *test)
{
    fake_t f;

    fake_init(&f);
    lh_rail_executor_t executor = lh_rail_executor_initializer(fake_accept, &f);
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 1U);
    lh_rail_task_t task = lh_rail_task_initializer(executor_no_work, lh_null, lh_null, lh_null);
    lh_rail_executor_submit(&executor, &task, &mailbox);
    lh_test_check_eq(test, f.last, &task);
}

lh_void
rail_executor_death_refused_submit_fails_the_check(lh_test_t *test)
{
    fake_t f;

    fake_init(&f);
    lh_rail_executor_t executor = lh_rail_executor_initializer(fake_accept, &f);
    lh_rail_mailbox_t mailbox;
    lh_rail_mailbox_init(&mailbox, 0U);
    lh_rail_task_t task = lh_rail_task_initializer(executor_no_work, lh_null, lh_null, lh_null);
    lh_test_check_death(test, lh_rail_executor_submit(&executor, &task, &mailbox));
}

lh_void
rail_executor_death_rejects_null_executor(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_rail_executor_get_accept_cb(lh_null));
    lh_test_check_death_of_assert(test, lh_rail_executor_set_context(lh_null, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(rail_executor_initializer, holds_the_call_and_its_state),
    lh_test_entry_of(rail_executor_init, fills_both_fields),
    lh_test_entry_of(rail_executor_try_accept, hands_over_with_the_context),
    lh_test_entry_of(rail_executor_try_submit, takes_a_place_and_names_the_mailbox),
    lh_test_entry_of(rail_executor_try_submit, full_mailbox_refuses_before_the_executor),
    lh_test_entry_of(rail_executor_try_submit, refusal_gives_the_place_back),
    lh_test_entry_of(rail_executor_submit, accepted_task_passes_the_check),
    lh_test_entry_of(rail_executor_death, refused_submit_fails_the_check),
    lh_test_entry_of(rail_executor_death, rejects_null_executor),
};

const lh_test_list_t lh_rail_executor_tests = lh_test_list_initializer(entries);
