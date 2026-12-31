/**
 * @file menu.c
 * @brief Win32 backend for `lh/os/system/menu.h`.
 */

#include <lh/os/system/menu.h>

#include <lh/core/cast/static.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/addr.h>
#include <lh/core/util/return.h>

#ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

wchar_t *
lh_os_system_win_menu_utf8_to_wide(lh_str_view_t text)
{
    const lh_usize_t size = lh_str_view_get_size(lh_addr_of(text));
    const lh_str_cptr data = lh_str_view_get_data(lh_addr_of(text));

    lh_return_if(size == 0U || lh_null_eq(data), lh_null);

    int wlen = MultiByteToWideChar(CP_UTF8, 0U, data, lh_cast_static(int, size), NULL, 0);

    lh_return_if(wlen <= 0, lh_null);

    wchar_t *wide = lh_ptr_rcast(
        wchar_t, lh_runtime_allocator_try_alloc((lh_cast_static(lh_usize_t, wlen) + 1U) *
                                                sizeof(wchar_t)));

    lh_return_if(lh_null_eq(wide), lh_null);

    if (MultiByteToWideChar(CP_UTF8, 0U, data, lh_cast_static(int, size), wide, wlen) <= 0)
    {
        lh_runtime_allocator_free(wide);
        return lh_null;
    }
    wide[wlen] = L'\0';
    return wide;
}

lh_u32_t
lh_os_system_menu_popup(lh_os_system_window_handle_t owner, const lh_os_menu_item_t *items,
                        lh_usize_t count, int x, int y)
{
    lh_return_if(lh_null_eq(items) || count == 0U, 0U);

    HMENU hmenu = CreatePopupMenu();

    lh_return_if(lh_null_eq(hmenu), 0U);

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        const lh_os_menu_item_kind_t kind = lh_os_menu_item_get_kind(lh_addr_of(items[i]));

        if (kind == lh_os_menu_item_kind_separator)
        {
            AppendMenuW(hmenu, MF_SEPARATOR, 0U, NULL);
            continue;
        }

        wchar_t *w_label = lh_os_system_win_menu_utf8_to_wide(
            lh_os_menu_item_get_label(lh_addr_of(items[i])));
        UINT flags = MF_STRING |
                     (lh_os_menu_item_is_enabled(lh_addr_of(items[i])) ? MF_ENABLED : MF_GRAYED);

        if (kind == lh_os_menu_item_kind_check &&
            lh_os_menu_item_is_checked(lh_addr_of(items[i])))
        {
            flags |= MF_CHECKED;
        }
        AppendMenuW(hmenu, flags, lh_cast_static(UINT_PTR, lh_os_menu_item_get_id(lh_addr_of(items[i]))),
                    lh_null_ne(w_label) ? w_label : L"");
        lh_runtime_allocator_free(w_label);
    }

    HWND hwnd = lh_null_ne(owner) ? *lh_cast_reinterpret(const HWND *, owner) : NULL;
    POINT pt = {x, y};

    if (hwnd != NULL)
    {
        ClientToScreen(hwnd, &pt);
        SetForegroundWindow(hwnd);
    }
    else
    {
        GetCursorPos(&pt);
    }

    const UINT cmd = lh_cast_static(
        UINT, TrackPopupMenuEx(hmenu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY, pt.x, pt.y,
                               hwnd, NULL));

    DestroyMenu(hmenu);
    return lh_cast_static(lh_u32_t, cmd);
}
