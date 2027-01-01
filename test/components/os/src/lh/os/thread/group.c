#include <lh/core/atomic/bool.h>
#include <lh/core/atomic/uint.h>
#include <lh/core/attribute/unused.h>
#include <lh/os/thread/group.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* A thread that runs until told to stop, and one that waits for another to end. */
struct job
{
    lh_atomic_bool_t stop;
    lh_atomic_bool_t running;
    lh_atomic_uint_t wakes;
    struct job *after;
};

lh_void
run(lh_ptr user)
{
    struct job *self = user;

    lh_atomic_bool_set_release(&self->running, lh_bool_true);
    while (!lh_atomic_bool_get_acquire(&self->stop))
    {
        LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(1U));
    }
    /* Ends only once the other one has been told to stop too. */
    while (self->after != lh_null && !lh_atomic_bool_get_acquire(&self->after->stop))
    {
        LH_ATTRIBUTE_UNUSED(lh_os_thread_sleep(1U));
    }
    lh_atomic_bool_set_release(&self->running, lh_bool_false);
}

lh_void
wake(lh_ptr user)
{
    struct job *self = user;

    lh_atomic_uint_fetch_add_acq_rel(&self->wakes, 1U);
    lh_atomic_bool_set_release(&self->stop, lh_bool_true);
}

lh_void
check_stopped_once(lh_test_t *test, const struct job *job)
{
    lh_test_check(test, !lh_atomic_bool_get_acquire(&job->running));
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&job->wakes), 1U);
}

lh_void
os_thread_group_stop_wakes_joins_and_frees_one_thread(lh_test_t *test)
{
    lh_os_thread_group_t group;
    struct job a = {0};

    lh_os_thread_group_init(&group);
    lh_os_thread_group_member_t *member =
        lh_os_thread_group_try_start(&group, run, wake, &a, -1, 0U);
    lh_test_require_ne(test, member, lh_null);
    lh_test_check_eq(test, lh_os_thread_group_get_count(&group), 1U);
    lh_test_check(test, lh_os_thread_group_stop(&group, member));
    check_stopped_once(test, &a);
    lh_test_check_eq(test, lh_os_thread_group_get_count(&group), 0U);
    lh_os_thread_group_deinit(&group);
}

lh_void
os_thread_group_stop_all_wakes_every_thread_before_joining(lh_test_t *test)
{
    lh_os_thread_group_t group;
    struct job a = {0};
    struct job b = {0};

    /* a waits for b's stop: joining a before waking b would hang. */
    a.after = &b;
    lh_os_thread_group_init(&group);
    lh_test_check_ne(test, lh_os_thread_group_try_start(&group, run, wake, &a, -1, 0U), lh_null);
    lh_test_check_ne(test, lh_os_thread_group_try_start(&group, run, wake, &b, -1, 0U), lh_null);
    lh_os_thread_group_stop_all(&group);
    check_stopped_once(test, &a);
    check_stopped_once(test, &b);
    /* Closed: nothing more starts. */
    lh_test_check_eq(test, lh_os_thread_group_try_start(&group, run, wake, &a, -1, 0U), lh_null);
    lh_os_thread_group_deinit(&group);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&a.wakes), 1U);
}

lh_void
os_thread_group_bad_arguments_and_strangers_are_refused(lh_test_t *test)
{
    lh_os_thread_group_t group;
    lh_os_thread_group_t other;
    struct job a = {0};

    lh_os_thread_group_init(&group);
    lh_os_thread_group_init(&other);
    lh_test_check_eq(test, lh_os_thread_group_try_start(&group, lh_null, wake, &a, -1, 0U),
                     lh_null);
    lh_test_check_eq(test, lh_os_thread_group_try_start(&group, run, lh_null, &a, -1, 0U), lh_null);
    lh_os_thread_group_member_t *member =
        lh_os_thread_group_try_start(&group, run, wake, &a, -1, 0U);
    lh_test_require_ne(test, member, lh_null);
    lh_test_check(test, !lh_os_thread_group_stop(&other, member));
    lh_test_check(test, !lh_os_thread_group_stop(&group, lh_null));
    lh_os_thread_group_deinit(&other);
    lh_os_thread_group_deinit(&group);
    lh_test_check_eq(test, lh_atomic_uint_get_acquire(&a.wakes), 1U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_thread_group, stop_wakes_joins_and_frees_one_thread),
    lh_test_entry_of(os_thread_group, stop_all_wakes_every_thread_before_joining),
    lh_test_entry_of(os_thread_group, bad_arguments_and_strangers_are_refused),
};

const lh_test_list_t lh_os_thread_group_tests = lh_test_list_initializer(entries);
