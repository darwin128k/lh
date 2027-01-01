/**
 * @file head.h
 * @brief The head of an HTTP answer as it comes out of a socket: ::lh_test_os_net_head_read.
 */

#ifndef LH_TEST_OS_NET_HEAD_H
#define LH_TEST_OS_NET_HEAD_H

#include <lh/core/compiler/extern/c.h>
#include <lh/os/net/socket.h>
#include <lh/test/string.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Everything up to and with the blank line that ends the head, or up to the close.
 *
 * Nothing after the blank line is taken out of @p socket.
 */
lh_test_string_t
lh_test_os_net_head_read(lh_os_net_socket_t *socket);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_OS_NET_HEAD_H */
