#include <lh/rail/task.h>
#include <lh/rail/task/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

struct calls
{
    int work;
    int complete;
    int destroy;
    lh_ptr local;
};

typedef struct calls calls_t;

lh_void
calls_init(calls_t *self)
{
    const calls_t zero = {0};

    *self = zero;
}

lh_void
record_work(lh_ptr user, lh_ptr local)
{
    calls_t *c = (calls_t *)user;
    ++c->work;
    c->local = local;
}

lh_void
record_complete(lh_ptr user)
{
    ++((calls_t *)user)->complete;
}

lh_void
record_destroy(lh_ptr user)
{
    ++((calls_t *)user)->destroy;
}

lh_void
rail_task_initializer_holds_the_calls_and_an_empty_link(lh_test_t *test)
{
    calls_t c;

    calls_init(&c);
    lh_rail_task_t task =
        lh_rail_task_initializer(record_work, record_complete, record_destroy, &c);
    lh_test_check_eq(test, lh_rail_task_get_work_cb(&task), record_work);
    lh_test_check_eq(test, lh_rail_task_get_complete_cb(&task), record_complete);
    lh_test_check_eq(test, lh_rail_task_get_destroy_cb(&task), record_destroy);
    lh_test_check_eq(test, lh_rail_task_get_user(&task), &c);
    lh_test_check_eq(test, lh_rail_task_get_next_task(&task), lh_null);
    lh_test_check_eq(test, lh_rail_task_get_mailbox(&task), lh_null);
    lh_test_check(test, !lh_rail_task_is_cancelled(&task));
}

lh_void
rail_task_set_each_field_stands_alone(lh_test_t *test)
{
    lh_rail_task_t task = lh_rail_task_initializer(record_work, lh_null, lh_null, lh_null);
    lh_rail_task_set_complete_cb(&task, record_complete);
    lh_test_check_eq(test, lh_rail_task_get_complete_cb(&task), record_complete);
    lh_test_check_eq(test, lh_rail_task_get_destroy_cb(&task), lh_null);
    lh_rail_task_set_destroy_cb(&task, record_destroy);
    lh_test_check_eq(test, lh_rail_task_get_destroy_cb(&task), record_destroy);
    calls_t c;

    calls_init(&c);
    lh_rail_task_set_user(&task, &c);
    lh_test_check_eq(test, lh_rail_task_get_user(&task), &c);
    lh_rail_task_set_work_cb(&task, lh_null);
    lh_test_check_eq(test, lh_rail_task_get_work_cb(&task), lh_null);
    struct lh_rail_mailbox *mailbox = (struct lh_rail_mailbox *)&c;
    lh_rail_task_set_mailbox(&task, mailbox);
    lh_test_check_eq(test, lh_rail_task_get_mailbox_mut(&task), mailbox);
    lh_test_check_eq(test, lh_rail_task_get_mailbox(&task), mailbox);
    lh_rail_task_set_cancelled(&task, lh_bool_true);
    lh_test_check(test, lh_rail_task_is_cancelled(&task));
}

lh_void
rail_task_init_clears_the_link(lh_test_t *test)
{
    lh_rail_task_t other = lh_rail_task_initializer(record_work, lh_null, lh_null, lh_null);
    lh_rail_task_t task;
    lh_atomic_ptr_set_relaxed(lh_rail_task_get_next_mut(&task), &other);
    calls_t c;

    calls_init(&c);
    lh_rail_task_set_mailbox(&task, (struct lh_rail_mailbox *)&c);
    lh_rail_task_set_cancelled(&task, lh_bool_true);
    lh_rail_task_init(&task, record_work, record_complete, record_destroy, &c);
    lh_test_check(test, !lh_rail_task_is_cancelled(&task));
    lh_test_check_eq(test, lh_rail_task_get_next_task(&task), lh_null);
    lh_test_check_eq(test, lh_rail_task_get_mailbox(&task), lh_null);
    lh_test_check_eq(test, lh_rail_task_get_user(&task), &c);
}

lh_void
rail_task_get_next_task_reads_the_link(lh_test_t *test)
{
    lh_rail_task_t first = lh_rail_task_initializer(record_work, lh_null, lh_null, lh_null);
    lh_rail_task_t second = lh_rail_task_initializer(record_work, lh_null, lh_null, lh_null);
    lh_atomic_ptr_set_release(lh_rail_task_get_next_mut(&first), &second);
    lh_test_check_eq(test, lh_rail_task_get_next_task(&first), &second);
    lh_test_check_eq(test, lh_rail_task_get_next(&first), lh_rail_task_get_next_mut(&first));
}

lh_void
rail_task_run_work_complete_and_destroy_receive_their_pointers(lh_test_t *test)
{
    int local = 0;
    calls_t c;

    calls_init(&c);
    lh_rail_task_t task =
        lh_rail_task_initializer(record_work, record_complete, record_destroy, &c);
    lh_rail_task_run_work(&task, &local);
    lh_test_check_eq(test, c.work, 1);
    lh_test_check_eq(test, c.local, &local);
    lh_rail_task_run_complete(&task);
    lh_test_check_eq(test, c.complete, 1);
    lh_rail_task_run_destroy(&task);
    lh_test_check_eq(test, c.destroy, 1);
}

lh_void
rail_task_run_absent_complete_and_destroy_do_nothing(lh_test_t *test)
{
    calls_t c;

    calls_init(&c);
    lh_rail_task_t task = lh_rail_task_initializer(record_work, lh_null, lh_null, &c);
    lh_rail_task_run_complete(&task);
    lh_rail_task_run_destroy(&task);
    lh_test_check_eq(test, c.complete, 0);
    lh_test_check_eq(test, c.destroy, 0);
}

lh_void
rail_task_death_rejects_null_task(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_rail_task_get_work_cb(lh_null));
    lh_test_check_death_of_assert(test, lh_rail_task_set_user(lh_null, lh_null));
    lh_test_check_death_of_assert(test, lh_rail_task_run_complete(lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(rail_task_initializer, holds_the_calls_and_an_empty_link),
    lh_test_entry_of(rail_task_set, each_field_stands_alone),
    lh_test_entry_of(rail_task_init, clears_the_link),
    lh_test_entry_of(rail_task_get_next_task, reads_the_link),
    lh_test_entry_of(rail_task_run, work_complete_and_destroy_receive_their_pointers),
    lh_test_entry_of(rail_task_run, absent_complete_and_destroy_do_nothing),
    lh_test_entry_of(rail_task_death, rejects_null_task),
};

const lh_test_list_t lh_rail_task_tests = lh_test_list_initializer(entries);
