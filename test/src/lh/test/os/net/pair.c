#include <lh/test/os/net/pair.h>

/* How long the two may take to find each other, in milliseconds. */
#define LH_TEST_OS_NET_PAIR_TIMEOUT 1000U

lh_bool_t
lh_test_os_net_pair_init(lh_test_os_net_pair_t *self)
{
    self->handles[0] = LH_OS_SYSTEM_NET_SOCKET_HANDLE_INVALID;
    self->handles[1] = LH_OS_SYSTEM_NET_SOCKET_HANDLE_INVALID;
    return lh_os_system_net_socket_pair(self->handles, LH_TEST_OS_NET_PAIR_TIMEOUT);
}

lh_void
lh_test_os_net_pair_deinit(lh_test_os_net_pair_t *self)
{
    lh_test_os_net_pair_close(self, 1U);
    lh_test_os_net_pair_close(self, 0U);
}

lh_void
lh_test_os_net_pair_close(lh_test_os_net_pair_t *self, lh_usize_t index)
{
    if (self->handles[index] != LH_OS_SYSTEM_NET_SOCKET_HANDLE_INVALID)
    {
        lh_os_system_net_socket_close(self->handles[index]);
        self->handles[index] = LH_OS_SYSTEM_NET_SOCKET_HANDLE_INVALID;
    }
}
