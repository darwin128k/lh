/**
 * @file family.h
 * @brief Generic font families for ::lh_os_font_try_find: ::lh_os_font_family_t.
 */

#ifndef LH_OS_FONT_FAMILY_H
#define LH_OS_FONT_FAMILY_H

/**
 * @enum lh_os_font_family
 * @brief Broad font family requested from the operating system.
 */
typedef enum lh_os_font_family
{
    /** Sans-serif system UI / body font. The default. */
    lh_os_font_family_ui = 0,
    /** Serif editorial font. */
    lh_os_font_family_serif = 1,
    /** Monospace code / fixed-width font. */
    lh_os_font_family_mono = 2
} lh_os_font_family_t; /**< System font family. */

#endif /* LH_OS_FONT_FAMILY_H */
