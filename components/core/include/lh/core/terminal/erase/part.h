/**
 * @file part.h
 * @brief Which part of a line or of the window is erased.
 */

#ifndef LH_TERMINAL_ERASE_PART_H
#define LH_TERMINAL_ERASE_PART_H

/**
 * @brief The part; the values are those of the terminal.
 */
typedef enum lh_terminal_erase_part
{
    lh_terminal_erase_part_after = 0,
    lh_terminal_erase_part_before = 1,
    lh_terminal_erase_part_all = 2
} lh_terminal_erase_part_t; /**< From the cursor on, up to the cursor, or everything. */

#endif /* LH_TERMINAL_ERASE_PART_H */
