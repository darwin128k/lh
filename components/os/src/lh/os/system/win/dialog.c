/**
 * @file dialog.c
 * @brief Win32 backend for `lh/os/system/dialog.h`.
 */

#include <lh/os/system/dialog.h>

#include <lh/core/cast/static.h>
#include <lh/core/char/map.h>
#include <lh/core/memory.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/addr.h>
#include <lh/core/util/return.h>
#include <lh/core/util/wstr/ptr.h>

#ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>

wchar_t *
lh_os_system_win_dialog_utf8_to_wide(lh_str_view_t text)
{
    const lh_usize_t size = lh_str_view_get_size(lh_addr_of(text));
    const lh_str_cptr data = lh_str_view_get_data(lh_addr_of(text));

    lh_return_if(size == 0U || lh_null_eq(data), lh_null);

    int wlen = MultiByteToWideChar(CP_UTF8, 0U, data, lh_cast_static(int, size), NULL, 0);

    lh_return_if(wlen <= 0, lh_null);

    wchar_t *wide = lh_ptr_rcast(
        wchar_t,
        lh_runtime_allocator_try_alloc((lh_cast_static(lh_usize_t, wlen) + 1U) * sizeof(wchar_t)));

    lh_return_if(lh_null_eq(wide), lh_null);

    int written = MultiByteToWideChar(CP_UTF8, 0U, data, lh_cast_static(int, size), wide, wlen);

    if (written <= 0)
    {
        lh_runtime_allocator_free(wide);
        return lh_null;
    }
    wide[wlen] = L'\0';
    return wide;
}

lh_bool_t
lh_os_system_win_dialog_wide_to_str(const wchar_t *wide, lh_str_t *out_str)
{
    lh_return_if(lh_null_eq(wide) || lh_null_eq(out_str), lh_bool_false);

    int bytes = WideCharToMultiByte(CP_UTF8, 0U, wide, -1, NULL, 0, NULL, NULL);

    lh_return_if(bytes <= 0, lh_bool_false);

    lh_char_t *utf8 =
        lh_ptr_rcast(lh_char_t, lh_runtime_allocator_try_alloc(lh_cast_static(lh_usize_t, bytes)));

    lh_return_if(lh_null_eq(utf8), lh_bool_false);

    int written = WideCharToMultiByte(CP_UTF8, 0U, wide, -1, utf8, bytes, NULL, NULL);

    if (written <= 0)
    {
        lh_runtime_allocator_free(utf8);
        return lh_bool_false;
    }
    lh_str_clear(out_str);
    lh_str_append(out_str, utf8, lh_cast_static(lh_usize_t, written - 1));
    lh_runtime_allocator_free(utf8);
    return lh_bool_true;
}

wchar_t *
lh_os_system_win_dialog_build_filter(lh_str_view_t label, lh_str_view_t extensions)
{
    const lh_usize_t ext_size = lh_str_view_get_size(lh_addr_of(extensions));

    lh_return_if(ext_size == 0U, lh_null);

    lh_str_t pattern;

    lh_str_init(lh_addr_of(pattern));

    const lh_str_cptr ext_data = lh_str_view_get_data(lh_addr_of(extensions));
    lh_bool_t at_start = lh_bool_true;

    for (lh_usize_t i = 0U; i < ext_size; ++i)
    {
        const lh_char_t ch = ext_data[i];

        if (ch == lh_char_map_semicolon)
        {
            lh_str_push_back(lh_addr_of(pattern), lh_char_map_semicolon);
            at_start = lh_bool_true;
            continue;
        }
        if (at_start)
        {
            lh_str_push_back(lh_addr_of(pattern), lh_char_map_asterisk);
            lh_str_push_back(lh_addr_of(pattern), lh_char_map_period);
            at_start = lh_bool_false;
        }
        lh_str_push_back(lh_addr_of(pattern), ch);
    }

    lh_str_view_t pat_view;

    lh_str_as_view(lh_addr_of(pattern), lh_addr_of(pat_view));

    wchar_t *w_pat = lh_os_system_win_dialog_utf8_to_wide(pat_view);

    lh_str_deinit(lh_addr_of(pattern));
    lh_return_if(lh_null_eq(w_pat), lh_null);

    wchar_t *w_label = lh_os_system_win_dialog_utf8_to_wide(label);
    const wchar_t *lbl = lh_null_ne(w_label) ? w_label : w_pat;
    const size_t lbl_len = lh_wstr_ptr_len(lbl);
    const size_t pat_len = lh_wstr_ptr_len(w_pat);
    const wchar_t all_lbl[] = L"All Files";
    const wchar_t all_pat[] = L"*.*";
    const size_t all_lbl_len = (sizeof(all_lbl) / sizeof(wchar_t)) - 1U;
    const size_t all_pat_len = (sizeof(all_pat) / sizeof(wchar_t)) - 1U;
    const size_t total = lbl_len + 1U + pat_len + 1U + all_lbl_len + 1U + all_pat_len + 2U;

    wchar_t *filter =
        lh_ptr_rcast(wchar_t, lh_runtime_allocator_try_alloc(total * sizeof(wchar_t)));

    if (lh_null_eq(filter))
    {
        lh_runtime_allocator_free(w_label);
        lh_runtime_allocator_free(w_pat);
        return lh_null;
    }

    wchar_t *dst = filter;

    const size_t lbl_bytes = (lbl_len + 1U) * sizeof(wchar_t);
    const size_t pat_bytes = (pat_len + 1U) * sizeof(wchar_t);
    const size_t all_lbl_bytes = (all_lbl_len + 1U) * sizeof(wchar_t);
    const size_t all_pat_bytes = (all_pat_len + 1U) * sizeof(wchar_t);

    lh_memory_copy(dst, lbl_bytes, lbl, lbl_bytes);
    dst += lbl_len + 1U;
    lh_memory_copy(dst, pat_bytes, w_pat, pat_bytes);
    dst += pat_len + 1U;
    lh_memory_copy(dst, all_lbl_bytes, all_lbl, all_lbl_bytes);
    dst += all_lbl_len + 1U;
    lh_memory_copy(dst, all_pat_bytes, all_pat, all_pat_bytes);
    dst += all_pat_len + 1U;
    *dst = L'\0';

    lh_runtime_allocator_free(w_label);
    lh_runtime_allocator_free(w_pat);
    return filter;
}

lh_bool_t
lh_os_system_dialog_try_open_file(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                  lh_str_view_t filter_label, lh_str_view_t extensions,
                                  lh_str_t *out_path)
{
    lh_return_if(lh_null_eq(out_path), lh_bool_false);

    wchar_t path_buf[4096];
    OPENFILENAMEW ofn;

    lh_memory_set(path_buf, sizeof(path_buf), 0);
    lh_memory_set(lh_addr_of(ofn), sizeof(ofn), 0);

    wchar_t *w_title = lh_os_system_win_dialog_utf8_to_wide(title);
    wchar_t *w_filter = lh_os_system_win_dialog_build_filter(filter_label, extensions);

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = lh_cast_reinterpret(HWND, owner);
    ofn.lpstrFilter = lh_null_ne(w_filter) ? w_filter : L"All Files\0*.*\0";
    ofn.nFilterIndex = 1U;
    ofn.lpstrFile = path_buf;
    ofn.nMaxFile = lh_cast_static(DWORD, sizeof(path_buf) / sizeof(wchar_t));
    ofn.lpstrTitle = w_title;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    const BOOL ok = GetOpenFileNameW(lh_addr_of(ofn));

    lh_runtime_allocator_free(w_filter);
    lh_runtime_allocator_free(w_title);
    lh_return_if(ok == FALSE, lh_bool_false);
    return lh_os_system_win_dialog_wide_to_str(path_buf, out_path);
}

lh_bool_t
lh_os_system_dialog_try_save_file(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                  lh_str_view_t default_name, lh_str_view_t filter_label,
                                  lh_str_view_t extensions, lh_str_t *out_path)
{
    lh_return_if(lh_null_eq(out_path), lh_bool_false);

    wchar_t path_buf[4096];
    OPENFILENAMEW ofn;

    lh_memory_set(path_buf, sizeof(path_buf), 0);
    lh_memory_set(lh_addr_of(ofn), sizeof(ofn), 0);

    wchar_t *w_name = lh_os_system_win_dialog_utf8_to_wide(default_name);

    if (lh_null_ne(w_name))
    {
        const size_t nlen = lh_wstr_ptr_len(w_name);

        if (nlen < (sizeof(path_buf) / sizeof(wchar_t)))
        {
            const size_t nbytes = (nlen + 1U) * sizeof(wchar_t);

            lh_memory_copy(path_buf, sizeof(path_buf), w_name, nbytes);
        }
        lh_runtime_allocator_free(w_name);
    }

    wchar_t *w_title = lh_os_system_win_dialog_utf8_to_wide(title);
    wchar_t *w_filter = lh_os_system_win_dialog_build_filter(filter_label, extensions);

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = lh_cast_reinterpret(HWND, owner);
    ofn.lpstrFilter = lh_null_ne(w_filter) ? w_filter : L"All Files\0*.*\0";
    ofn.nFilterIndex = 1U;
    ofn.lpstrFile = path_buf;
    ofn.nMaxFile = lh_cast_static(DWORD, sizeof(path_buf) / sizeof(wchar_t));
    ofn.lpstrTitle = w_title;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    const BOOL ok = GetSaveFileNameW(lh_addr_of(ofn));

    lh_runtime_allocator_free(w_filter);
    lh_runtime_allocator_free(w_title);
    lh_return_if(ok == FALSE, lh_bool_false);
    return lh_os_system_win_dialog_wide_to_str(path_buf, out_path);
}

lh_bool_t
lh_os_system_dialog_try_open_folder(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                    lh_str_t *out_path)
{
    lh_return_if(lh_null_eq(out_path), lh_bool_false);

    wchar_t *w_title = lh_os_system_win_dialog_utf8_to_wide(title);
    BROWSEINFOW bi;

    lh_memory_set(lh_addr_of(bi), sizeof(bi), 0);
    bi.hwndOwner = lh_cast_reinterpret(HWND, owner);
    bi.lpszTitle = w_title;
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(lh_addr_of(bi));

    lh_runtime_allocator_free(w_title);
    lh_return_if(lh_null_eq(pidl), lh_bool_false);

    wchar_t path_buf[4096];
    const BOOL ok = SHGetPathFromIDListW(pidl, path_buf);

    CoTaskMemFree(pidl);
    lh_return_if(ok == FALSE, lh_bool_false);
    return lh_os_system_win_dialog_wide_to_str(path_buf, out_path);
}

lh_os_dialog_choice_t
lh_os_system_dialog_message(lh_os_system_window_handle_t owner, lh_str_view_t title,
                            lh_str_view_t text, lh_os_dialog_buttons_t buttons)
{
    HWND hwnd = lh_null_ne(owner) ? *lh_cast_reinterpret(const HWND *, owner) : NULL;
    wchar_t *w_title = lh_os_system_win_dialog_utf8_to_wide(title);
    wchar_t *w_text = lh_os_system_win_dialog_utf8_to_wide(text);
    UINT flags = MB_OK | MB_ICONINFORMATION;

    switch (buttons)
    {
    case lh_os_dialog_buttons_ok_cancel:
        flags = MB_OKCANCEL | MB_ICONQUESTION;
        break;
    case lh_os_dialog_buttons_yes_no:
        flags = MB_YESNO | MB_ICONQUESTION;
        break;
    case lh_os_dialog_buttons_yes_no_cancel:
        flags = MB_YESNOCANCEL | MB_ICONQUESTION;
        break;
    case lh_os_dialog_buttons_ok:
    default:
        break;
    }

    const int res = MessageBoxW(hwnd, lh_null_ne(w_text) ? w_text : L"",
                                lh_null_ne(w_title) ? w_title : L"", flags);

    lh_runtime_allocator_free(w_text);
    lh_runtime_allocator_free(w_title);
    switch (res)
    {
    case IDOK:
        return lh_os_dialog_choice_ok;
    case IDYES:
        return lh_os_dialog_choice_yes;
    case IDNO:
        return lh_os_dialog_choice_no;
    case IDCANCEL:
        return lh_os_dialog_choice_cancel;
    default:
        return lh_os_dialog_choice_none;
    }
}
