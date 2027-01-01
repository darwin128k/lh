#include <lh/test/thread.h>

#include <pthread.h>
#include <sched.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(pthread_t) <= sizeof(lh_ptr), "a thread fits in the handle");

lh_ptr
lh_test_thread_enter(lh_ptr context)
{
    const lh_test_thread_t *self = context;

    self->run(self->context);
    return lh_null;
}

lh_void
lh_test_thread_start(lh_test_thread_t *self, lh_test_thread_fn run, lh_ptr context)
{
    pthread_t thread;

    self->run = run;
    self->context = context;
    if (pthread_create(&thread, lh_null, lh_test_thread_enter, self) != 0)
    {
        abort();
    }
    memcpy(&self->handle, &thread, sizeof(thread));
}

lh_void
lh_test_thread_join(lh_test_thread_t *self)
{
    pthread_t thread;

    memcpy(&thread, &self->handle, sizeof(thread));
    pthread_join(thread, lh_null);
}

lh_void
lh_test_thread_yield(lh_void)
{
    sched_yield();
}

lh_ptr
lh_test_thread_get_id(lh_void)
{
    const pthread_t thread = pthread_self();
    lh_ptr id = lh_null;

    memcpy(&id, &thread, sizeof(thread));
    return id;
}
