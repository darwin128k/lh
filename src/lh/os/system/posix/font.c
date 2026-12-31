/**
 * @file font.c
 * @brief POSIX/Linux backend for `lh/os/system/font.h`.
 */

#include <lh/os/system/font.h>

#include <lh/core/util/return.h>

#include <unistd.h>

lh_bool_t
lh_os_system_posix_font_try_candidates(const char *const *paths, lh_usize_t count,
                                        lh_str_t *out_path)
{
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        if (access(paths[i], R_OK) == 0)
        {
            lh_str_view_t path;

            lh_str_view_init(lh_addr_of(path), paths[i]);
            lh_str_assign_view(out_path, path);
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

lh_bool_t
lh_os_system_posix_font_try_exact(lh_os_font_family_t family, lh_os_font_style_t style,
                                    lh_str_t *out_path)
{
    static const char *const ui_reg[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf"};
    static const char *const ui_bold[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf"};
    static const char *const ui_ital[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Oblique.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Italic.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Italic.ttf"};
    static const char *const ui_bi[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-BoldItalic.ttf"};
    static const char *const serif_reg[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSerif-Regular.ttf"};
    static const char *const serif_bold[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSerif-Bold.ttf"};
    static const char *const serif_ital[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Italic.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSerif-Italic.ttf"};
    static const char *const serif_bi[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif-BoldItalic.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSerif-BoldItalic.ttf"};
    static const char *const mono_reg[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf"};
    static const char *const mono_bold[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Bold.ttf"};
    static const char *const mono_ital[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Oblique.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Italic.ttf"};
    static const char *const mono_bi[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-BoldOblique.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-BoldItalic.ttf"};

    const char *const *list = ui_reg;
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
    return lh_os_system_posix_font_try_candidates(list, count, out_path);
}

lh_bool_t
lh_os_system_font_try_find(lh_os_font_family_t family, lh_os_font_style_t style,
                           lh_str_t *out_path)
{
    lh_return_if(lh_null_eq(out_path), lh_bool_false);
    if (lh_os_system_posix_font_try_exact(family, style, out_path))
    {
        return lh_bool_true;
    }
    if (style != lh_os_font_style_regular &&
        lh_os_system_posix_font_try_exact(family, lh_os_font_style_regular, out_path))
    {
        return lh_bool_true;
    }
    if (family != lh_os_font_family_ui)
    {
        return lh_os_system_posix_font_try_exact(lh_os_font_family_ui, lh_os_font_style_regular,
                                                 out_path);
    }
    return lh_bool_false;
}
