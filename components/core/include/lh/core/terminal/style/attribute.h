/**
 * @file attribute.h
 * @brief How text is drawn besides its colour.
 */

#ifndef LH_TERMINAL_STYLE_ATTRIBUTE_H
#define LH_TERMINAL_STYLE_ATTRIBUTE_H

/**
 * @brief An attribute; the values are those of the terminal.
 */
typedef enum lh_terminal_style_attribute
{
    lh_terminal_style_attribute_bold = 1,
    lh_terminal_style_attribute_dim = 2,
    lh_terminal_style_attribute_italic = 3,
    lh_terminal_style_attribute_underline = 4,
    lh_terminal_style_attribute_reverse = 7
} lh_terminal_style_attribute_t; /**< Bold, dim, italic, underlined, or colours swapped. */

#endif /* LH_TERMINAL_STYLE_ATTRIBUTE_H */
