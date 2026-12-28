/**
 * @file font.c
 * @brief Win32 backend for `lh/os/system/font.h`.
 */

#include <lh/os/system/font.h>

#include <lh/core/cast/static.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/addr.h>
#include <lh/core/util/return.h>

#ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shlobj.h>

lh_bool_t
lh_os_system_win_font_try_candidates(const wchar_t *fonts_dir, const wchar_t *const *names,
                                      lh_usize_t count, lh_str_t *out_path)
{
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        wchar_t full[MAX_PATH];
        lh_usize_t pos = 0U;

        while (fonts_dir[pos] != L'\0' && pos + 2U < MAX_PATH)
        {
            full[pos] = fonts_dir[pos];
            ++pos;
        }
        full[pos++] = L'\\';
        for (lh_usize_t j = 0U; names[i][j] != L'\0' && pos + 1U < MAX_PATH; ++j)
        {
            full[pos++] = names[i][j];
        }
        full[pos] = L'\0';
        const DWORD attrs = GetFileAttributesW(full);

        if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0U)
        {
            continue;
        }

        const int bytes = WideCharToMultiByte(CP_UTF8, 0U, full, -1, NULL, 0, NULL, NULL);

        if (bytes <= 1)
        {
            continue;
        }

        lh_char_t *utf8 =
            lh_ptr_rcast(lh_char_t, lh_runtime_allocator_try_alloc(lh_cast_static(lh_usize_t, bytes)));

        if (lh_null_eq(utf8))
        {
            return lh_bool_false;
        }
        if (WideCharToMultiByte(CP_UTF8, 0U, full, -1, utf8, bytes, NULL, NULL) > 0)
        {
            lh_str_clear(out_path);
            lh_str_append(out_path, utf8, lh_cast_static(lh_usize_t, bytes - 1));
            lh_runtime_allocator_free(utf8);
            return lh_bool_true;
        }
        lh_runtime_allocator_free(utf8);
    }
    return lh_bool_false;
}

lh_bool_t
lh_os_system_win_font_try_exact(const wchar_t *fonts_dir, lh_os_font_family_t family,
                                  lh_os_font_style_t style, lh_str_t *out_path)
{
    static const wchar_t *const ui_reg[] = {L"segoeui.ttf", L"arial.ttf", L"tahoma.ttf"};
    static const wchar_t *const ui_bold[] = {L"segoeuib.ttf", L"arialbd.ttf", L"tahomabd.ttf"};
    static const wchar_t *const ui_ital[] = {L"segoeuii.ttf", L"ariali.ttf"};
    static const wchar_t *const ui_bi[] = {L"segoeuiz.ttf", L"arialbi.ttf"};
    static const wchar_t *const serif_reg[] = {L"georgia.ttf", L"times.ttf"};
    static const wchar_t *const serif_bold[] = {L"georgiab.ttf", L"timesbd.ttf"};
    static const wchar_t *const serif_ital[] = {L"georgiai.ttf", L"timesi.ttf"};
    static const wchar_t *const serif_bi[] = {L"georgiaz.ttf", L"timesbi.ttf"};
    static const wchar_t *const mono_reg[] = {L"consola.ttf", L"cour.ttf"};
    static const wchar_t *const mono_bold[] = {L"consolab.ttf", L"courbd.ttf"};
    static const wchar_t *const mono_ital[] = {L"consolai.ttf", L"couri.ttf"};
    static const wchar_t *const mono_bi[] = {L"consolaz.ttf", L"courbi.ttf"};

    const wchar_t *const *list = ui_reg;
    lh_usize_t count = sizeof(ui_reg) / sizeof(ui_reg[0]);

    if (family == lh_os_font_family_serif)
    {
        switch (style)
        {
        case lh_os_font_style_bold:
            list = serif_bold;
            count = sizeof(serif_bold) / sizeof(serif_bold[0]);
            break;
        case lh_os_font_style_italic:
            list = serif_ital;
            count = sizeof(serif_ital) / sizeof(serif_ital[0]);
            break;
        case lh_os_font_style_bold_italic:
            list = serif_bi;
            count = sizeof(serif_bi) / sizeof(serif_bi[0]);
            break;
        case lh_os_font_style_regular:
        default:
            list = serif_reg;
            count = sizeof(serif_reg) / sizeof(serif_reg[0]);
            break;
        }
    }
    else if (family == lh_os_font_family_mono)
    {
        switch (style)
        {
        case lh_os_font_style_bold:
            list = mono_bold;
            count = sizeof(mono_bold) / sizeof(mono_bold[0]);
            break;
        case lh_os_font_style_italic:
            list = mono_ital;
            count = sizeof(mono_ital) / sizeof(mono_ital[0]);
            break;
        case lh_os_font_style_bold_italic:
            list = mono_bi;
            count = sizeof(mono_bi) / sizeof(mono_bi[0]);
            break;
        case lh_os_font_style_regular:
        default:
            list = mono_reg;
            count = sizeof(mono_reg) / sizeof(mono_reg[0]);
            break;
        }
    }
    else
    {
        switch (style)
        {
        case lh_os_font_style_bold:
            list = ui_bold;
            count = sizeof(ui_bold) / sizeof(ui_bold[0]);
            break;
        case lh_os_font_style_italic:
            list = ui_ital;
            count = sizeof(ui_ital) / sizeof(ui_ital[0]);
            break;
        case lh_os_font_style_bold_italic:
            list = ui_bi;
            count = sizeof(ui_bi) / sizeof(ui_bi[0]);
            break;
        case lh_os_font_style_regular:
        default:
            list = ui_reg;
            count = sizeof(ui_reg) / sizeof(ui_reg[0]);
            break;
        }
    }
    return lh_os_system_win_font_try_candidates(fonts_dir, list, count, out_path);
}

lh_bool_t
lh_os_system_font_try_find(lh_os_font_family_t family, lh_os_font_style_t style,
                           lh_str_t *out_path)
{
    lh_return_if(lh_null_eq(out_path), lh_bool_false);

    wchar_t fonts_dir[MAX_PATH];

    if (FAILED(SHGetFolderPathW(NULL, CSIDL_FONTS, NULL, 0, fonts_dir)))
    {
        return lh_bool_false;
    }
    if (lh_os_system_win_font_try_exact(fonts_dir, family, style, out_path))
    {
        return lh_bool_true;
    }
    if (style != lh_os_font_style_regular &&
        lh_os_system_win_font_try_exact(fonts_dir, family, lh_os_font_style_regular, out_path))
    {
        return lh_bool_true;
    }
    if (family != lh_os_font_family_ui)
    {
        return lh_os_system_win_font_try_exact(fonts_dir, lh_os_font_family_ui,
                                               lh_os_font_style_regular, out_path);
    }
    return lh_bool_false;
}
