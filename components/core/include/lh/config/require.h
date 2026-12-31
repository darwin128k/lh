/**
 * @file require.h
 * @brief Shared compile-time guard macro (::lh_config_require) for optional LH subsystems.
 *
 * Headers that require a library option from `<lh/config.h>` (for instance
 * ::LH_LIBRARY_OPTION_OS, ::LH_LIBRARY_OPTION_OS_WINDOW, or
 * ::LH_LIBRARY_OPTION_SQL_SQLITE) include this header and invoke
 * ::lh_config_require once at file scope instead of repeating `#if ... #error`
 * guards across every header.
 */

#ifndef LH_CONFIG_REQUIRE_H
#define LH_CONFIG_REQUIRE_H

#include <lh/config.h>
#include <lh/core/assert/static.h>

/**
 * @def lh_config_require(option, header)
 * @brief Fail compilation with `"<header> requires <option>"` when @p option is off.
 *
 * Expands to ::lh_assert_static so C and C++ translation units reject
 * misconfigured feature includes identically with a single shared brick.
 *
 * @param option Preprocessor option macro from `<lh/config.h>` (must evaluate to non-zero).
 * @param header String literal naming the guarded header (e.g. `"lh/os/alloc.h"`).
 */
#define lh_config_require(option, header) lh_assert_static((option), header " requires " #option)

#endif /* LH_CONFIG_REQUIRE_H */
