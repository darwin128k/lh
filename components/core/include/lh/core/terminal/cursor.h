/**
 * @file cursor.h
 * @brief Move, hide and show the cursor.
 *
 * Rows and columns count from `1`, the upper left corner. The cursor stops at the edges of
 * the window; it never scrolls it.
 */

#ifndef LH_TERMINAL_CURSOR_H
#define LH_TERMINAL_CURSOR_H

#include <lh/core/terminal/cursor/direction.h>
#include <lh/core/terminal/sequence.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Move by @p count cells.
 *
 * Nothing is written for `0`, which a terminal would take for `1`.
 *
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_cursor_move(lh_io_writer_t *writer, lh_terminal_cursor_direction_t direction,
                        lh_uint_t count);

/**
 * @brief Move to @p row and @p column of the window, both from `1`.
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_cursor_set_position(lh_io_writer_t *writer, lh_uint_t row, lh_uint_t column);

/**
 * @brief Move to @p column, from `1`, of the row the cursor is in.
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_cursor_set_column(lh_io_writer_t *writer, lh_uint_t column);

/**
 * @brief Show the cursor or hide it, as while a picture is drawn.
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_cursor_set_visible(lh_io_writer_t *writer, lh_bool_t visible);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TERMINAL_CURSOR_H */
