#include <stdlib.h>

#include <lh/core/atomic/bool.h>
#include <lh/core/atomic/uint.h>
#include <lh/rail/base/initializer.h>
#include <lh/rail/context/initializer.h>
#include <lh/rail/runtime/base.h>
#include <lh/rail/thread.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/os/rail/dispatch.h>
#include <lh/test/thread.h>

/* Shared record of what happened, and where. */
struct trace
{
    lh_ptr open_on;
    lh_ptr close_on;
    lh_ptr closed_local;
    int opens;
    int closes;
};

/* What a context opens for its tasks. */
static int local_value;

lh_ptr
trace_open(lh_ptr user)
{
    struct trace *self = user;

    self->open_on = lh_test_thread_get_id();
    ++self->opens;
    return &local_value;
}

lh_void
trace_close(lh_ptr user, lh_ptr local)
{
    struct trace *self = user;

    self->close_on = lh_test_thread_get_id();
    self->closed_local = local;
    ++self->closes;
}

/* One task: optionally waits on a gate, records order and thread. */
struct job
{
    lh_rail_task_t task;
    /* Waited for, when there is one. */
    const lh_atomic_bool_t *gate;
    lh_atomic_bool_t is_started;
    /* Place among the tasks that share the counter `ran`, when there is one. */
    int *ran;
    int place;
    lh_ptr ran_on;
    lh_ptr local;
    int completes;
    int destroys;
};

lh_void
job_work(lh_ptr user, lh_ptr local)
{
    struct job *self = user;

    lh_atomic_bool_set_release(&self->is_started, lh_bool_true);
    while (self->gate != lh_null && !lh_atomic_bool_get_acquire(self->gate))
    {
        lh_test_thread_yield();
    }
    self->ran_on = lh_test_thread_get_id();
    self->local = local;
    if (self->ran != lh_null)
    {
        self->place = (*self->ran)++; /* only the executor's thread writes it */
    }
}

lh_void
job_complete(lh_ptr user)
{
    ++((struct job *)user)->completes;
}

lh_void
job_destroy(lh_ptr user)
{
    ++((struct job *)user)->destroys;
}

lh_void
job_init(struct job *self)
{
    *self = (struct job){0};
    lh_rail_task_init(&self->task, job_work, job_complete, job_destroy, self);
}

lh_void
job_wait_for_start(const struct job *self)
{
    while (!lh_atomic_bool_get_acquire(&self->is_started))
    {
        lh_test_thread_yield();
    }
}

/* A thread executor without a context, and the mailbox its tasks come back to. */
struct scene
{
    lh_rail_context_t context;
    lh_rail_mailbox_t mailbox;
    lh_rail_thread_t executor;
};

lh_bool_t
thread_scene_init(struct scene *self, lh_uint_t capacity)
{
    const lh_rail_context_t context = lh_rail_context_initializer(lh_null, lh_null, lh_null);

    self->context = context;
    lh_rail_mailbox_init(&self->mailbox, capacity);
    return lh_rail_thread_try_start(&self->executor, &self->context);
}

lh_bool_t
scene_submit(struct scene *self, struct job *job)
{
    return lh_rail_executor_try_submit(lh_rail_thread_get_executor(&self->executor), &job->task,
                                       &self->mailbox);
}

lh_bool_t
scene_try_stop(struct scene *self, lh_rail_stop_kind_t kind, lh_u32_t timeout_ms)
{
    return lh_rail_thread_try_stop(&self->executor, kind, timeout_ms);
}

lh_void
check_done(lh_test_t *test, const struct job *job, int completes)
{
    lh_test_check_eq(test, job->completes, completes);
    lh_test_check_eq(test, job->destroys, 1);
}

lh_void
rail_thread_try_start_context_opens_and_closes_on_the_thread(lh_test_t *test)
{
    struct trace t = {0};
    lh_rail_context_t context = lh_rail_context_initializer(trace_open, trace_close, &t);
    lh_rail_mailbox_t mailbox;
    lh_rail_thread_t executor;
    struct job j;

    lh_rail_mailbox_init(&mailbox, 4U);
    lh_test_require(test, lh_rail_thread_try_start(&executor, &context));
    job_init(&j);
    lh_test_check(test, lh_rail_executor_try_submit(lh_rail_thread_get_executor(&executor), &j.task,
                                                    &mailbox));
    lh_test_check_eq(test, lh_test_os_rail_dispatch(&mailbox, 1U), 1U);
    lh_test_check(test, lh_rail_thread_try_stop(&executor, lh_rail_stop_kind_drain, 10000U));
    lh_rail_thread_destroy(&executor);
    lh_test_check_eq(test, t.opens, 1);
    lh_test_check_eq(test, t.closes, 1);
    lh_test_check_ne(test, t.open_on, lh_test_thread_get_id());
    lh_test_check_eq(test, j.ran_on, t.open_on);
    lh_test_check_eq(test, t.close_on, t.open_on);
    lh_test_check_eq(test, j.local, (lh_ptr)&local_value);
    lh_test_check_eq(test, t.closed_local, (lh_ptr)&local_value);
    check_done(test, &j, 1);
}

lh_void
rail_thread_submit_tasks_run_in_submission_order(lh_test_t *test)
{
    enum
    {
        count = 200
    };

    struct job jobs[count];
    struct scene scene;
    int ran = 0;

    lh_test_require(test, thread_scene_init(&scene, count));
    for (int i = 0; i < count; ++i)
    {
        job_init(&jobs[i]);
        jobs[i].ran = &ran;
        lh_test_check(test, scene_submit(&scene, &jobs[i]));
    }
    lh_test_check_eq(test, lh_test_os_rail_dispatch(&scene.mailbox, count), count);
    lh_rail_thread_destroy(&scene.executor);
    lh_test_check_eq(test, ran, count);
    for (int i = 0; i < count; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, jobs[i].place, i);
        check_done(test, &jobs[i], 1);
        lh_test_check_eq(test, jobs[i].local, lh_null);
    }
}

/* Drain: everything accepted runs, then the thread ends; new tasks are refused. */
lh_void
rail_thread_try_stop_drain_runs_every_accepted_task(lh_test_t *test)
{
    enum
    {
        count = 50
    };

    struct job jobs[count];
    struct job late;
    struct scene scene;

    lh_test_require(test, thread_scene_init(&scene, count + 1));
    for (int i = 0; i < count; ++i)
    {
        job_init(&jobs[i]);
        lh_test_check(test, scene_submit(&scene, &jobs[i]));
    }
    lh_test_check(test, scene_try_stop(&scene, lh_rail_stop_kind_drain, 10000U));
    job_init(&late);
    lh_test_check(test, !scene_submit(&scene, &late));
    lh_test_check_eq(test, lh_rail_mailbox_get_used_count(&scene.mailbox), count);
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&scene.mailbox), count);
    lh_rail_thread_destroy(&scene.executor);
    for (int i = 0; i < count; ++i)
    {
        lh_test_at(test, i);
        check_done(test, &jobs[i], 1);
    }
    lh_test_check_eq(test, late.destroys, 0);
}

/* Cancel: the running task finishes, the rest get destroy only — at dispatch. */
lh_void
rail_thread_try_stop_cancel_drops_what_has_not_started(lh_test_t *test)
{
    enum
    {
        count = 10
    };

    struct job jobs[count];
    struct scene scene;
    lh_atomic_bool_t gate = {0};

    lh_test_require(test, thread_scene_init(&scene, count));
    for (int i = 0; i < count; ++i)
    {
        job_init(&jobs[i]);
        jobs[i].gate = i == 0 ? &gate : lh_null;
        lh_test_check(test, scene_submit(&scene, &jobs[i]));
    }
    job_wait_for_start(&jobs[0]);
    /* The first task is stuck: the stop cannot end yet. */
    lh_test_check(test, !scene_try_stop(&scene, lh_rail_stop_kind_cancel, 0U));
    lh_test_check(test, !scene_try_stop(&scene, lh_rail_stop_kind_cancel, 30U));
    lh_atomic_bool_set_release(&gate, lh_bool_true);
    lh_test_check(test, scene_try_stop(&scene, lh_rail_stop_kind_cancel, 10000U));
    /* Nothing was delivered behind the owner's back. */
    for (int i = 0; i < count; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, jobs[i].completes + jobs[i].destroys, 0);
    }
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&scene.mailbox), count);
    lh_rail_thread_destroy(&scene.executor);
    for (int i = 0; i < count; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, lh_atomic_bool_get_acquire(&jobs[i].is_started), i == 0);
        check_done(test, &jobs[i], i == 0 ? 1 : 0);
    }
}

/* A drain may become a cancel. */
lh_void
rail_thread_try_stop_drain_turns_into_cancel(lh_test_t *test)
{
    struct scene scene;
    struct job first;
    struct job second;
    lh_atomic_bool_t gate = {0};

    lh_test_require(test, thread_scene_init(&scene, 2U));
    job_init(&first);
    job_init(&second);
    first.gate = &gate;
    lh_test_check(test, scene_submit(&scene, &first));
    lh_test_check(test, scene_submit(&scene, &second));
    job_wait_for_start(&first);
    lh_test_check(test, !scene_try_stop(&scene, lh_rail_stop_kind_drain, 0U));
    lh_test_check(test, !scene_try_stop(&scene, lh_rail_stop_kind_cancel, 0U));
    lh_atomic_bool_set_release(&gate, lh_bool_true);
    lh_test_check(test, scene_try_stop(&scene, lh_rail_stop_kind_drain, 10000U));
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&scene.mailbox), 2U);
    lh_rail_thread_destroy(&scene.executor);
    lh_test_check_eq(test, first.completes, 1);
    check_done(test, &second, 0);
}

/* One of several threads that submit to the same executor. */
struct submitter
{
    lh_test_thread_t thread;
    struct scene *scene;
    struct job *jobs;
    int count;
    int refused;
};

lh_void
submitter_run(lh_ptr context)
{
    struct submitter *self = context;

    for (int i = 0; i < self->count; ++i)
    {
        self->refused += scene_submit(self->scene, &self->jobs[i]) ? 0 : 1;
    }
}

/* Several submitters at once into one thread executor. */
lh_void
rail_thread_submit_from_many_threads(lh_test_t *test)
{
    enum
    {
        submitters_count = 4,
        per_submitter = 2000,
        count = submitters_count * per_submitter
    };

    struct submitter submitters[submitters_count];
    struct scene scene;
    struct job *jobs = malloc(count * sizeof(*jobs));

    lh_test_require_ne(test, jobs, lh_null);
    lh_test_require(test, thread_scene_init(&scene, count));
    for (int i = 0; i < count; ++i)
    {
        job_init(&jobs[i]);
    }
    for (int i = 0; i < submitters_count; ++i)
    {
        submitters[i].scene = &scene;
        submitters[i].jobs = jobs + i * per_submitter;
        submitters[i].count = per_submitter;
        submitters[i].refused = 0;
        lh_test_thread_start(&submitters[i].thread, submitter_run, &submitters[i]);
    }
    for (int i = 0; i < submitters_count; ++i)
    {
        lh_test_thread_join(&submitters[i].thread);
        lh_test_check_eq(test, submitters[i].refused, 0);
    }
    lh_test_check_eq(test, lh_test_os_rail_dispatch(&scene.mailbox, count), count);
    lh_rail_thread_destroy(&scene.executor);
    for (int i = 0; i < count; ++i)
    {
        lh_test_at(test, i);
        check_done(test, &jobs[i], 1);
    }
    free(jobs);
}

/* Destroy without a stop drains first. */
lh_void
rail_thread_destroy_drains_without_a_stop(lh_test_t *test)
{
    struct scene scene;
    struct job jobs[3];

    lh_test_require(test, thread_scene_init(&scene, 3U));
    for (int i = 0; i < 3; ++i)
    {
        job_init(&jobs[i]);
        lh_test_check(test, scene_submit(&scene, &jobs[i]));
    }
    lh_rail_thread_destroy(&scene.executor);
    lh_test_check_eq(test, lh_rail_mailbox_dispatch(&scene.mailbox), 3U);
    for (int i = 0; i < 3; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, jobs[i].completes, 1);
    }
}

lh_void
rail_thread_try_start_refuses_on_a_base_without_threads(lh_test_t *test)
{
    lh_rail_base_t saved = lh_rail_base_empty_initializer();
    lh_rail_context_t context = lh_rail_context_initializer(lh_null, lh_null, lh_null);
    lh_rail_thread_t thread;

    lh_rail_base_assign(&saved, lh_rail_runtime_base_get());
    lh_rail_base_set_thread_start_cb(lh_rail_runtime_base_get_mut(), lh_null);
    lh_test_check(test, !lh_rail_thread_try_start(&thread, &context));
    lh_rail_base_assign(lh_rail_runtime_base_get_mut(), &saved);
}

lh_void
rail_thread_death_rejects_null_thread(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_rail_thread_get_executor(lh_null));
    lh_test_check_death_of_assert(test,
                                  lh_rail_thread_try_stop(lh_null, lh_rail_stop_kind_drain, 0U));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(rail_thread_try_start, context_opens_and_closes_on_the_thread),
    lh_test_entry_of(rail_thread_submit, tasks_run_in_submission_order),
    lh_test_entry_of(rail_thread_try_stop, drain_runs_every_accepted_task),
    lh_test_entry_of(rail_thread_try_stop, cancel_drops_what_has_not_started),
    lh_test_entry_of(rail_thread_try_stop, drain_turns_into_cancel),
    lh_test_entry_of(rail_thread_submit, from_many_threads),
    lh_test_entry_of(rail_thread_destroy, drains_without_a_stop),
    lh_test_entry_of(rail_thread_try_start, refuses_on_a_base_without_threads),
    lh_test_entry_of(rail_thread_death, rejects_null_thread),
};

const lh_test_list_t lh_rail_thread_tests = lh_test_list_initializer(entries);
