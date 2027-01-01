/**
 * @file pair.h
 * @brief Two sockets connected to each other: `lh_test_os_net_pair_*`.
 */

#ifndef LH_TEST_OS_NET_PAIR_H
#define LH_TEST_OS_NET_PAIR_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/os/system/net/socket.h>

/** @brief Number of ends of a pair. */
#define LH_TEST_OS_NET_PAIR_COUNT 2

/** @brief Both ends of a connection. */
struct lh_test_os_net_pair
{
    /** The ends; a closed one is `LH_OS_SYSTEM_NET_SOCKET_HANDLE_INVALID`. */
    lh_os_system_net_socket_handle_t handles[LH_TEST_OS_NET_PAIR_COUNT];
};

/** @copybrief lh_test_os_net_pair */
typedef struct lh_test_os_net_pair lh_test_os_net_pair_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Connect the two; ::lh_bool_false, and both closed, when the system cannot. */
lh_bool_t
lh_test_os_net_pair_init(lh_test_os_net_pair_t *self);

/** @brief Close both ends. */
lh_void
lh_test_os_net_pair_deinit(lh_test_os_net_pair_t *self);

/** @brief Close the end at @p index, if it is open. */
lh_void
lh_test_os_net_pair_close(lh_test_os_net_pair_t *self, lh_usize_t index);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_OS_NET_PAIR_H */
