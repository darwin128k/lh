/**
 * @file clipboard.c
 * @brief Win32 backend for `lh/os/system/clipboard.h`.
 */

#include <lh/os/system/clipboard.h>

#include <lh/core/cast/static.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/return.h>

#ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

lh_bool_t
lh_os_system_clipboard_has_text(void)
{
    return IsClipboardFormatAvailable(CF_UNICODETEXT) != FALSE ? lh_bool_true : lh_bool_false;
}

lh_bool_t
lh_os_system_clipboard_try_get_text(lh_str_t *out_text)
{
    lh_return_if(lh_null_eq(out_text), lh_bool_false);
    lh_return_if(IsClipboardFormatAvailable(CF_UNICODETEXT) == FALSE, lh_bool_false);
    lh_return_if(OpenClipboard(NULL) == FALSE, lh_bool_false);

    HANDLE data = GetClipboardData(CF_UNICODETEXT);

    if (lh_null_eq(data))
    {
        CloseClipboard();
        return lh_bool_false;
    }

    const wchar_t *wide = lh_ptr_rcast(const wchar_t, GlobalLock(data));

    if (lh_null_eq(wide))
    {
        CloseClipboard();
        return lh_bool_false;
    }

    int bytes = WideCharToMultiByte(CP_UTF8, 0U, wide, -1, NULL, 0, NULL, NULL);

    if (bytes <= 0)
    {
        GlobalUnlock(data);
        CloseClipboard();
        return lh_bool_false;
    }

    lh_char_t *utf8 = lh_ptr_rcast(lh_char_t, lh_runtime_allocator_try_alloc(lh_cast_static(lh_usize_t, bytes)));

    if (lh_null_eq(utf8))
    {
        GlobalUnlock(data);
        CloseClipboard();
        return lh_bool_false;
    }

    int written = WideCharToMultiByte(CP_UTF8, 0U, wide, -1, utf8, bytes, NULL, NULL);

    GlobalUnlock(data);
    CloseClipboard();

    if (written <= 0)
    {
        lh_runtime_allocator_free(utf8);
        return lh_bool_false;
    }

    lh_str_clear(out_text);
    lh_str_append(out_text, utf8, lh_cast_static(lh_usize_t, written - 1));
    lh_runtime_allocator_free(utf8);
    return lh_bool_true;
}

lh_bool_t
lh_os_system_clipboard_try_set_text(lh_str_view_t text)
{
    const lh_str_cptr data = lh_str_view_get_data(lh_addr_of(text));
    const lh_usize_t size = lh_str_view_get_size(lh_addr_of(text));

    if (size == 0U || lh_null_eq(data))
    {
        lh_return_if(OpenClipboard(NULL) == FALSE, lh_bool_false);
        EmptyClipboard();
        CloseClipboard();
        return lh_bool_true;
    }

    int wlen = MultiByteToWideChar(CP_UTF8, 0U, data, lh_cast_static(int, size), NULL, 0);

    lh_return_if(wlen <= 0, lh_bool_false);

    HGLOBAL hmem = GlobalAlloc(GMEM_MOVEABLE,
                               (lh_cast_static(SIZE_T, wlen) + 1U) * sizeof(wchar_t));

    lh_return_if(lh_null_eq(hmem), lh_bool_false);

    wchar_t *wide = lh_ptr_rcast(wchar_t, GlobalLock(hmem));

    if (lh_null_eq(wide))
    {
        GlobalFree(hmem);
        return lh_bool_false;
    }

    int written = MultiByteToWideChar(CP_UTF8, 0U, data, lh_cast_static(int, size), wide, wlen);

    if (written <= 0)
    {
        GlobalUnlock(hmem);
        GlobalFree(hmem);
        return lh_bool_false;
    }

    wide[wlen] = L'\0';
    GlobalUnlock(hmem);

    if (OpenClipboard(NULL) == FALSE)
    {
        GlobalFree(hmem);
        return lh_bool_false;
    }

    EmptyClipboard();

    if (lh_null_eq(SetClipboardData(CF_UNICODETEXT, hmem)))
    {
        GlobalFree(hmem);
        CloseClipboard();
        return lh_bool_false;
    }

    CloseClipboard();
    return lh_bool_true;
}
