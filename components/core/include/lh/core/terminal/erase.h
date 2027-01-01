/**
 * @file erase.h
 * @brief Erase a line or the window.
 *
 * The cell under the cursor belongs to every part. The cursor stays where it is: to start
 * over in an empty window, move it with ::lh_terminal_cursor_set_position as well.
 */

#ifndef LH_TERMINAL_ERASE_H
#define LH_TERMINAL_ERASE_H

#include <lh/core/terminal/erase/part.h>
#include <lh/core/terminal/sequence.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Erase @p part of the row the cursor is in.
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_erase_line(lh_io_writer_t *writer, lh_terminal_erase_part_t part);

/**
 * @brief Erase @p part of the window.
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_erase_window(lh_io_writer_t *writer, lh_terminal_erase_part_t part);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TERMINAL_ERASE_H */
