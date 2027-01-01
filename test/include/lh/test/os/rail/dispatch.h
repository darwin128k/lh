/**
 * @file dispatch.h
 * @brief The answers of another thread, waited for: ::lh_test_os_rail_dispatch.
 */

#ifndef LH_TEST_OS_RAIL_DISPATCH_H
#define LH_TEST_OS_RAIL_DISPATCH_H

#include <lh/core/compiler/extern/c.h>
#include <lh/rail/mailbox.h>

/** @brief How long the tasks may take, in milliseconds. */
#ifndef LH_TEST_OS_RAIL_DISPATCH_TIMEOUT
#    define LH_TEST_OS_RAIL_DISPATCH_TIMEOUT 20000U
#endif

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Dispatch @p mailbox until @p count tasks were delivered or the time is over.
 * @return Number of tasks delivered.
 */
lh_uint_t
lh_test_os_rail_dispatch(lh_rail_mailbox_t *mailbox, lh_uint_t count);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_OS_RAIL_DISPATCH_H */
