#include <lh/os/tick.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* A clock that reads zero is not a clock that is fast, and nothing above it can
   tell those two apart: every timer, every deadline and every measurement built
   on this returns zero and reports that it worked. This file shipped exactly
   that to every POSIX build — the real branch tested a macro whose header was
   included inside it, so it was never compiled in. So the first thing to pin is
   that the clock runs at all. */
lh_void
os_tick_the_clock_reads_a_time_and_not_a_zero(lh_test_t *test)
{
    const lh_u64_t us = lh_os_tick_us();

    lh_test_check_gt(test, us, 0u);
    lh_test_check_gt(test, lh_os_tick_ms(), 0);
    lh_test_check_ge(test, lh_os_tick_us(), us);
}

lh_void
os_tick_the_clock_goes_forward(lh_test_t *test)
{
    const lh_u64_t before = lh_os_tick_us();
    lh_u64_t after = before;

    /* Bounded, so a clock that never moves fails the check instead of hanging the
       run — which is the other half of what a zero clock would look like. */
    for (int i = 0; i < 200000 && after == before; ++i)
    {
        after = lh_os_tick_us();
    }
    lh_test_check_gt(test, after, before);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_tick, the_clock_reads_a_time_and_not_a_zero),
    lh_test_entry_of(os_tick, the_clock_goes_forward),
};

const lh_test_list_t lh_os_tick_tests = lh_test_list_initializer(entries);
