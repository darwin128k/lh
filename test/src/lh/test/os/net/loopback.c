#include <lh/test/os/net/loopback.h>

lh_net_ip4_socket_addr_t
lh_test_os_net_loopback_get_addr(lh_net_port_t port)
{
    lh_net_ip4_t ip;
    lh_net_ip4_socket_addr_t addr;

    lh_net_ip4_init(&ip, 127, 0, 0, 1);
    lh_net_ip4_socket_addr_init(&addr, &ip, port);
    return addr;
}

lh_net_port_t
lh_test_os_net_loopback_get_free_port(lh_void)
{
    lh_net_ip4_socket_addr_t addr = lh_test_os_net_loopback_get_addr(0U);
    lh_os_net_socket_t probe;
    lh_net_port_t port = 0U;

    lh_os_net_socket_init(&probe);
    if (lh_os_net_socket_open(&probe, lh_net_socket_type_tcp) &&
        lh_os_net_socket_bind(&probe, &addr) && lh_os_net_socket_get_local_addr(&probe, &addr))
    {
        port = lh_net_ip4_socket_addr_get_port(&addr);
    }
    lh_os_net_socket_close(&probe);
    return port;
}

lh_bool_t
lh_test_os_net_loopback_connect(lh_os_net_socket_t *socket, lh_net_port_t port)
{
    const lh_net_ip4_socket_addr_t addr = lh_test_os_net_loopback_get_addr(port);

    lh_os_net_socket_init(socket);
    if (!lh_os_net_socket_open(socket, lh_net_socket_type_tcp))
    {
        return lh_bool_false;
    }
    if (!lh_os_net_socket_connect(socket, &addr))
    {
        lh_os_net_socket_close(socket);
        return lh_bool_false;
    }
    return lh_bool_true;
}
