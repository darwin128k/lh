#include <lh/test/os/deadline.h>

#include <lh/os/thread.h>
#include <lh/os/tick.h>

lh_void
lh_test_os_deadline_init(lh_test_os_deadline_t *self, lh_u32_t ms)
{
    self->end = lh_os_tick_us() + (lh_u64_t)ms * 1000U;
}

lh_bool_t
lh_test_os_deadline_is_over(const lh_test_os_deadline_t *self)
{
    return lh_os_tick_us() >= self->end;
}

lh_bool_t
lh_test_os_deadline_wait(const lh_test_os_deadline_t *self)
{
    return !lh_test_os_deadline_is_over(self) && lh_os_thread_sleep(1U);
}
