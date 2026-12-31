/**
 * @file system.c
 * @brief Implementation of `lh/os/clipboard/backend/system.h`.
 */

#include <lh/os/clipboard/backend/system.h>

#include <lh/core/attribute/unused.h>
#include <lh/os/system/clipboard.h>

lh_bool_t
lh_os_clipboard_backend_system_has_text(lh_ptr context)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_system_clipboard_has_text();
}

lh_bool_t
lh_os_clipboard_backend_system_get_text(lh_ptr context, lh_str_t *out_text)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_system_clipboard_try_get_text(out_text);
}

lh_bool_t
lh_os_clipboard_backend_system_set_text(lh_ptr context, lh_str_view_t text)
{
    LH_ATTRIBUTE_UNUSED(context);
    return lh_os_system_clipboard_try_set_text(text);
}

lh_void
lh_os_clipboard_backend_system_init(lh_os_clipboard_backend_t *backend)
{
    lh_os_clipboard_backend_init(backend);
    lh_os_clipboard_backend_set_has_text(backend, lh_os_clipboard_backend_system_has_text);
    lh_os_clipboard_backend_set_get_text(backend, lh_os_clipboard_backend_system_get_text);
    lh_os_clipboard_backend_set_set_text(backend, lh_os_clipboard_backend_system_set_text);
}
