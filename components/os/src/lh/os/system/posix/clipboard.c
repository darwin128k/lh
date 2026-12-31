/**
 * @file clipboard.c
 * @brief POSIX/X11 stub for `lh/os/system/clipboard.h`.
 */

#include <lh/os/system/clipboard.h>

#include <lh/core/attribute/unused.h>

lh_bool_t
lh_os_system_clipboard_has_text(void)
{
    return lh_bool_false;
}

lh_bool_t
lh_os_system_clipboard_try_get_text(lh_str_t *out_text)
{
    LH_ATTRIBUTE_UNUSED(out_text);
    return lh_bool_false;
}

lh_bool_t
lh_os_system_clipboard_try_set_text(lh_str_view_t text)
{
    LH_ATTRIBUTE_UNUSED(text);
    return lh_bool_false;
}
