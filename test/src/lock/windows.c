#include <lh/test/lock.h>

#ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

static CRITICAL_SECTION the_lock;

lh_void
lh_test_lock_init(lh_void)
{
    InitializeCriticalSection(&the_lock);
}

lh_void
lh_test_lock_enter(lh_void)
{
    EnterCriticalSection(&the_lock);
}

lh_void
lh_test_lock_leave(lh_void)
{
    LeaveCriticalSection(&the_lock);
}
