/**
 * @file color.h
 * @brief The sixteen colours that every colour terminal has.
 *
 * They are names, not shades: the person at the terminal chooses what its red looks like.
 */

#ifndef LH_TERMINAL_STYLE_COLOR_H
#define LH_TERMINAL_STYLE_COLOR_H

/**
 * @brief A colour; the bright one of each is eight above it.
 */
typedef enum lh_terminal_style_color
{
    lh_terminal_style_color_black = 0,
    lh_terminal_style_color_red = 1,
    lh_terminal_style_color_green = 2,
    lh_terminal_style_color_yellow = 3,
    lh_terminal_style_color_blue = 4,
    lh_terminal_style_color_magenta = 5,
    lh_terminal_style_color_cyan = 6,
    lh_terminal_style_color_white = 7,
    lh_terminal_style_color_bright_black = 8,
    lh_terminal_style_color_bright_red = 9,
    lh_terminal_style_color_bright_green = 10,
    lh_terminal_style_color_bright_yellow = 11,
    lh_terminal_style_color_bright_blue = 12,
    lh_terminal_style_color_bright_magenta = 13,
    lh_terminal_style_color_bright_cyan = 14,
    lh_terminal_style_color_bright_white = 15
} lh_terminal_style_color_t; /**< One of the sixteen colours. */

#endif /* LH_TERMINAL_STYLE_COLOR_H */
