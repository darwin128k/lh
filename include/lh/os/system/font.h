/**
 * @file font.h
 * @brief Native OS font discovery contract implemented by each window backend.
 *
 * Requires ::LH_LIBRARY_OPTION_OS_WINDOW.
 */

#ifndef LH_OS_SYSTEM_FONT_H
#define LH_OS_SYSTEM_FONT_H

#include <lh/config/require.h>
#include <lh/core/str.h>
#include <lh/os/font/family.h>
#include <lh/os/font/style.h>

lh_config_require(LH_LIBRARY_OPTION_OS_WINDOW, "lh/os/system/font.h");

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Locate a system TrueType font file matching @p family and @p style
 *        and store its UTF-8 path in @p out_path.
 */
lh_bool_t
lh_os_system_font_try_find(lh_os_font_family_t family, lh_os_font_style_t style,
                           lh_str_t *out_path);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_SYSTEM_FONT_H */
