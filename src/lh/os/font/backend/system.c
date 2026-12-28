/**
 * @file system.c
 * @brief Implementation of `lh/os/font/backend/system.h`.
 */

#include <lh/os/font/backend/system.h>

#include <lh/core/attribute/unused.h>
#include <lh/os/system/font.h>

lh_bool_t
lh_os_font_backend_system_find(lh_ptr context, lh_os_font_family_t family, lh_os_font_style_t style,
                               lh_str_t *out_path)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_system_font_try_find(family, style, out_path);
}

lh_void
lh_os_font_backend_system_init(lh_os_font_backend_t *backend)
{
    lh_os_font_backend_init(backend);
    lh_os_font_backend_set_find(backend, lh_os_font_backend_system_find);
}
