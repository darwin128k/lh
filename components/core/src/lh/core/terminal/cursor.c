#include <lh/core/terminal/cursor.h>

#include <lh/core/char/map.h>

/** The private mode that shows the cursor. */
#define LH_TERMINAL_CURSOR_MODE_VISIBLE 25U

lh_bool_t
lh_terminal_cursor_move(lh_io_writer_t *writer, lh_terminal_cursor_direction_t direction,
                        lh_uint_t count)
{
    return count == 0U || lh_terminal_sequence_write(writer, lh_char_map_nul, lh_addr_of(count), 1U,
                                                     lh_cast_static(lh_char_t, direction))
               ? lh_bool_true
               : lh_bool_false;
}

lh_bool_t
lh_terminal_cursor_set_position(lh_io_writer_t *writer, lh_uint_t row, lh_uint_t column)
{
    const lh_uint_t params[] = {row, column};

    return lh_terminal_sequence_write(writer, lh_char_map_nul, params, 2U, 'H');
}

lh_bool_t
lh_terminal_cursor_set_column(lh_io_writer_t *writer, lh_uint_t column)
{
    return lh_terminal_sequence_write(writer, lh_char_map_nul, lh_addr_of(column), 1U, 'G');
}

lh_bool_t
lh_terminal_cursor_set_visible(lh_io_writer_t *writer, lh_bool_t visible)
{
    const lh_uint_t mode = LH_TERMINAL_CURSOR_MODE_VISIBLE;

    return lh_terminal_sequence_write(writer, lh_char_map_question, lh_addr_of(mode), 1U,
                                      visible ? 'h' : 'l');
}
