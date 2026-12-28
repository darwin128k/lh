/**
 * @file fn.h
 * @brief Function type ::lh_os_font_backend_find_fn.
 */

#ifndef LH_OS_FONT_BACKEND_FIND_FN_H
#define LH_OS_FONT_BACKEND_FIND_FN_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>
#include <lh/core/str.h>
#include <lh/os/font/family.h>
#include <lh/os/font/style.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_font_backend_find_fn
 * @brief Locate a TrueType font file matching @p family and @p style.
 *
 * On success writes the UTF-8 file path into @p out_path and returns
 * ::lh_bool_true. On failure returns ::lh_bool_false.
 *
 * @param context  Backend-owned context pointer.
 * @param family   Requested font family.
 * @param style    Requested font style.
 * @param out_path Caller-owned string receiving the UTF-8 font path.
 * @return ::lh_bool_true when a matching font file was found.
 */
typedef lh_bool_t(lh_os_font_backend_find_fn)(lh_ptr context, lh_os_font_family_t family,
                                              lh_os_font_style_t style, lh_str_t *out_path);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_FONT_BACKEND_FIND_FN_H */
