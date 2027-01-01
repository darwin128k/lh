#include <lh/test/thread.h>

lh_void
lh_test_thread_run(lh_test_thread_fn run, lh_ptr context)
{
    lh_test_thread_t thread;

    lh_test_thread_start(&thread, run, context);
    lh_test_thread_join(&thread);
}
