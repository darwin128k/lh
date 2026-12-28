/**
 * @file dialog.c
 * @brief POSIX/X11 stub for `lh/os/system/dialog.h`.
 */

#include <lh/os/system/dialog.h>

#include <lh/core/attribute/unused.h>

lh_bool_t
lh_os_system_dialog_try_open_file(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                  lh_str_view_t filter_label, lh_str_view_t extensions,
                                  lh_str_t *out_path)
{
    LH_ATTRIBUTE_UNUSED(owner);
    LH_ATTRIBUTE_UNUSED(title);
    LH_ATTRIBUTE_UNUSED(filter_label);
    LH_ATTRIBUTE_UNUSED(extensions);
    LH_ATTRIBUTE_UNUSED(out_path);
    return lh_bool_false;
}

lh_bool_t
lh_os_system_dialog_try_save_file(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                  lh_str_view_t default_name, lh_str_view_t filter_label,
                                  lh_str_view_t extensions, lh_str_t *out_path)
{
    LH_ATTRIBUTE_UNUSED(owner);
    LH_ATTRIBUTE_UNUSED(title);
    LH_ATTRIBUTE_UNUSED(default_name);
    LH_ATTRIBUTE_UNUSED(filter_label);
    LH_ATTRIBUTE_UNUSED(extensions);
    LH_ATTRIBUTE_UNUSED(out_path);
    return lh_bool_false;
}

lh_bool_t
lh_os_system_dialog_try_open_folder(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                    lh_str_t *out_path)
{
    LH_ATTRIBUTE_UNUSED(owner);
    LH_ATTRIBUTE_UNUSED(title);
    LH_ATTRIBUTE_UNUSED(out_path);
    return lh_bool_false;
}

lh_os_dialog_choice_t
lh_os_system_dialog_message(lh_os_system_window_handle_t owner, lh_str_view_t title,
                            lh_str_view_t text, lh_os_dialog_buttons_t buttons)
{
    LH_ATTRIBUTE_UNUSED(owner);
    LH_ATTRIBUTE_UNUSED(title);
    LH_ATTRIBUTE_UNUSED(text);
    LH_ATTRIBUTE_UNUSED(buttons);
    return lh_os_dialog_choice_none;
}
