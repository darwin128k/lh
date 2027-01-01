#include <lh/test/os/rail/dispatch.h>

#include <lh/test/os/deadline.h>
#include <lh/test/thread.h>

lh_uint_t
lh_test_os_rail_dispatch(lh_rail_mailbox_t *mailbox, lh_uint_t count)
{
    lh_test_os_deadline_t end;
    lh_uint_t delivered = 0U;

    lh_test_os_deadline_init(&end, LH_TEST_OS_RAIL_DISPATCH_TIMEOUT);
    while (delivered < count && !lh_test_os_deadline_is_over(&end))
    {
        delivered += lh_rail_mailbox_dispatch(mailbox);
        lh_test_thread_yield();
    }
    return delivered;
}
