/**
 * @file system.h
 * @brief The system backend of font discovery: ::lh_os_font_backend_t over
 *        `lh/os/system/font.h`.
 *
 * Requires ::LH_LIBRARY_OPTION_OS_WINDOW.
 */

#ifndef LH_OS_FONT_BACKEND_SYSTEM_H
#define LH_OS_FONT_BACKEND_SYSTEM_H

#include <lh/config/require.h>
#include <lh/os/font/backend.h>

lh_config_require(LH_LIBRARY_OPTION_OS_WINDOW, "lh/os/font/backend/system.h");

LH_COMPILER_EXTERN_C_BEGIN

/** @brief `find`: ::lh_os_system_font_try_find. */
lh_bool_t
lh_os_font_backend_system_find(lh_ptr context, lh_os_font_family_t family, lh_os_font_style_t style,
                               lh_str_t *out_path);

/**
 * @brief Populate @p backend with the system font discovery slots.
 *
 * @param backend Table to initialize; checked by ::lh_assert_runtime_ref.
 */
lh_void
lh_os_font_backend_system_init(lh_os_font_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FONT_BACKEND_SYSTEM_H */
