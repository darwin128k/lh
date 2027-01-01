/**
 * @file loopback.h
 * @brief Connections within this machine, over 127.0.0.1: `lh_test_os_net_loopback_*`.
 */

#ifndef LH_TEST_OS_NET_LOOPBACK_H
#define LH_TEST_OS_NET_LOOPBACK_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/os/net/socket.h>

LH_COMPILER_EXTERN_C_BEGIN

/** @brief 127.0.0.1 with @p port; a port of 0 lets the system choose. */
lh_net_ip4_socket_addr_t
lh_test_os_net_loopback_get_addr(lh_net_port_t port);

/** @brief A port that was free a moment ago; 0 when the system would not say. */
lh_net_port_t lh_test_os_net_loopback_get_free_port(lh_void);

/** @brief Connect @p socket to @p port; ::lh_bool_false, and @p socket closed, when it cannot. */
lh_bool_t
lh_test_os_net_loopback_connect(lh_os_net_socket_t *socket, lh_net_port_t port);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_OS_NET_LOOPBACK_H */
