#include <lh/test/thread.h>

#include <stdlib.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

DWORD WINAPI
lh_test_thread_enter(LPVOID context)
{
    const lh_test_thread_t *self = context;

    self->run(self->context);
    return 0u;
}

lh_void
lh_test_thread_start(lh_test_thread_t *self, lh_test_thread_fn run, lh_ptr context)
{
    self->run = run;
    self->context = context;
    self->handle = CreateThread(lh_null, 0, lh_test_thread_enter, self, 0, lh_null);
    if (self->handle == lh_null)
    {
        abort();
    }
}

lh_void
lh_test_thread_join(lh_test_thread_t *self)
{
    WaitForSingleObject(self->handle, INFINITE);
    CloseHandle(self->handle);
}

lh_void
lh_test_thread_yield(lh_void)
{
    SwitchToThread();
}

lh_ptr
lh_test_thread_get_id(lh_void)
{
    return (lh_ptr)(ULONG_PTR)GetCurrentThreadId();
}
