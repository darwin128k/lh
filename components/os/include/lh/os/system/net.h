/**
 * @file net.h
 * @brief Kernel process-wide networking setup (Winsock startup on Windows;
 *        nothing on POSIX).
 *
 * Requires ::LH_LIBRARY_OPTION_OS.
 */

#ifndef LH_OS_SYSTEM_NET_H
#define LH_OS_SYSTEM_NET_H

#include <lh/config/require.h>
#include <lh/core/void.h>
#include <lh/core/bool.h>

lh_config_require(LH_LIBRARY_OPTION_OS, "lh/os/system/net.h");

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Prepare the native socket stack for use in this process.
 * @return ::lh_bool_true on success, ::lh_bool_false if the native call failed.
 */
lh_bool_t
lh_os_system_net_init(void);

/**
 * @brief Undo one successful ::lh_os_system_net_init.
 */
lh_void
lh_os_system_net_deinit(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_SYSTEM_NET_H */
