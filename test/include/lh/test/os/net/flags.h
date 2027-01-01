/**
 * @file flags.h
 * @brief What the system knows about a non-blocking socket: ::lh_test_os_net_check_flags.
 */

#ifndef LH_TEST_OS_NET_FLAGS_H
#define LH_TEST_OS_NET_FLAGS_H

#include <lh/core/compiler/extern/c.h>
#include <lh/os/system/net/socket/handle.h>
#include <lh/test/check.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Check that no child process inherits @p handle and that it does not block.
 *
 * Windows does not say whether a socket blocks, so there only the former is checked.
 */
lh_void
lh_test_os_net_check_flags(lh_test_t *test, lh_os_system_net_socket_handle_t handle);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_OS_NET_FLAGS_H */
