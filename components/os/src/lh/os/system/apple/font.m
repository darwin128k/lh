/**
 * @file font.m
 * @brief AppKit / macOS backend for `lh/os/system/font.h`.
 */

#import <AppKit/AppKit.h>

#include <lh/os/system/font.h>

#include <lh/core/cast/static.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_os_system_apple_font_try_candidates(const char *const *paths, lh_usize_t count,
                                        lh_str_t *out_path)
{
    NSFileManager *fm = [NSFileManager defaultManager];

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        NSString *ns_path = [NSString stringWithUTF8String:paths[i]];

        if (ns_path != nil && [fm isReadableFileAtPath:ns_path])
        {
            const char *utf8 = [ns_path UTF8String];

            if (utf8 != NULL)
            {
                lh_str_clear(out_path);
                lh_str_append(
                    out_path, utf8,
                    lh_cast_static(lh_usize_t, [ns_path lengthOfBytesUsingEncoding:NSUTF8StringEncoding]));
                return lh_bool_true;
            }
        }
    }
    return lh_bool_false;
}

lh_bool_t
lh_os_system_apple_font_try_exact(lh_os_font_family_t family, lh_os_font_style_t style,
                                    lh_str_t *out_path)
{
    static const char *const ui_reg[] = {"/Library/Fonts/Arial.ttf",
                                         "/System/Library/Fonts/Supplemental/Arial.ttf",
                                         "/Library/Fonts/Verdana.ttf",
                                         "/System/Library/Fonts/Supplemental/Verdana.ttf"};
    static const char *const ui_bold[] = {"/Library/Fonts/Arial Bold.ttf",
                                          "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
                                          "/Library/Fonts/Verdana Bold.ttf",
                                          "/System/Library/Fonts/Supplemental/Verdana Bold.ttf"};
    static const char *const ui_ital[] = {"/Library/Fonts/Arial Italic.ttf",
                                          "/System/Library/Fonts/Supplemental/Arial Italic.ttf",
                                          "/Library/Fonts/Verdana Italic.ttf",
                                          "/System/Library/Fonts/Supplemental/Verdana Italic.ttf"};
    static const char *const ui_bi[] = {"/Library/Fonts/Arial Bold Italic.ttf",
                                        "/System/Library/Fonts/Supplemental/Arial Bold Italic.ttf"};
    static const char *const serif_reg[] = {"/Library/Fonts/Georgia.ttf",
                                            "/System/Library/Fonts/Supplemental/Georgia.ttf",
                                            "/Library/Fonts/Times New Roman.ttf",
                                            "/System/Library/Fonts/Supplemental/Times New Roman.ttf"};
    static const char *const serif_bold[] = {
        "/Library/Fonts/Georgia Bold.ttf", "/System/Library/Fonts/Supplemental/Georgia Bold.ttf",
        "/Library/Fonts/Times New Roman Bold.ttf",
        "/System/Library/Fonts/Supplemental/Times New Roman Bold.ttf"};
    static const char *const serif_ital[] = {
        "/Library/Fonts/Georgia Italic.ttf", "/System/Library/Fonts/Supplemental/Georgia Italic.ttf",
        "/Library/Fonts/Times New Roman Italic.ttf",
        "/System/Library/Fonts/Supplemental/Times New Roman Italic.ttf"};
    static const char *const serif_bi[] = {
        "/Library/Fonts/Georgia Bold Italic.ttf",
        "/System/Library/Fonts/Supplemental/Georgia Bold Italic.ttf"};
    static const char *const mono_reg[] = {"/Library/Fonts/Courier New.ttf",
                                           "/System/Library/Fonts/Supplemental/Courier New.ttf",
                                           "/System/Library/Fonts/Monaco.ttf"};
    static const char *const mono_bold[] = {
        "/Library/Fonts/Courier New Bold.ttf",
        "/System/Library/Fonts/Supplemental/Courier New Bold.ttf"};
    static const char *const mono_ital[] = {
        "/Library/Fonts/Courier New Italic.ttf",
        "/System/Library/Fonts/Supplemental/Courier New Italic.ttf"};
    static const char *const mono_bi[] = {
        "/Library/Fonts/Courier New Bold Italic.ttf",
        "/System/Library/Fonts/Supplemental/Courier New Bold Italic.ttf"};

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
    return lh_os_system_apple_font_try_candidates(list, count, out_path);
}

lh_bool_t
lh_os_system_font_try_find(lh_os_font_family_t family, lh_os_font_style_t style,
                           lh_str_t *out_path)
{
    lh_return_if(lh_null_eq(out_path), lh_bool_false);
    @autoreleasepool
    {
        if (lh_os_system_apple_font_try_exact(family, style, out_path))
        {
            return lh_bool_true;
        }
        if (style != lh_os_font_style_regular &&
            lh_os_system_apple_font_try_exact(family, lh_os_font_style_regular, out_path))
        {
            return lh_bool_true;
        }
        if (family != lh_os_font_family_ui)
        {
            return lh_os_system_apple_font_try_exact(lh_os_font_family_ui,
                                                     lh_os_font_style_regular, out_path);
        }
        return lh_bool_false;
    }
}
