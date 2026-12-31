/**
 * @file style.h
 * @brief Font weight/slant styles for ::lh_os_font_try_find: ::lh_os_font_style_t.
 */

#ifndef LH_OS_FONT_STYLE_H
#define LH_OS_FONT_STYLE_H

/**
 * @enum lh_os_font_style
 * @brief Weight and slant variant of a system font.
 */
typedef enum lh_os_font_style
{
    /** Regular upright face. */
    lh_os_font_style_regular = 0,
    /** Bold upright face. */
    lh_os_font_style_bold = 1,
    /** Italic / oblique face. */
    lh_os_font_style_italic = 2,
    /** Bold italic / oblique face. */
    lh_os_font_style_bold_italic = 3
} lh_os_font_style_t; /**< System font style. */

#endif /* LH_OS_FONT_STYLE_H */
