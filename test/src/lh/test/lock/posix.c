#include <lh/test/lock.h>

#include <pthread.h>

static pthread_mutex_t the_lock;

lh_void
lh_test_lock_init(lh_void)
{
    pthread_mutexattr_t attributes;

    pthread_mutexattr_init(&attributes);
    pthread_mutexattr_settype(&attributes, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&the_lock, &attributes);
    pthread_mutexattr_destroy(&attributes);
}

lh_void
lh_test_lock_enter(lh_void)
{
    pthread_mutex_lock(&the_lock);
}

lh_void
lh_test_lock_leave(lh_void)
{
    pthread_mutex_unlock(&the_lock);
}
