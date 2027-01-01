/**
 * @file direction.h
 * @brief Where the cursor moves.
 */

#ifndef LH_TERMINAL_CURSOR_DIRECTION_H
#define LH_TERMINAL_CURSOR_DIRECTION_H

/**
 * @brief A direction; the values are the letters of the sequences.
 */
typedef enum lh_terminal_cursor_direction
{
    lh_terminal_cursor_direction_up = 'A',
    lh_terminal_cursor_direction_down = 'B',
    lh_terminal_cursor_direction_right = 'C',
    lh_terminal_cursor_direction_left = 'D'
} lh_terminal_cursor_direction_t; /**< Up, down, right or left. */

#endif /* LH_TERMINAL_CURSOR_DIRECTION_H */
