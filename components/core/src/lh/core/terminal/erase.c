#include <lh/core/terminal/erase.h>

#include <lh/core/char/map.h>

lh_bool_t
lh_terminal_erase_line(lh_io_writer_t *writer, lh_terminal_erase_part_t part)
{
    const lh_uint_t param = lh_cast_static(lh_uint_t, part);

    return lh_terminal_sequence_write(writer, lh_char_map_nul, lh_addr_of(param), 1U, 'K');
}

lh_bool_t
lh_terminal_erase_window(lh_io_writer_t *writer, lh_terminal_erase_part_t part)
{
    const lh_uint_t param = lh_cast_static(lh_uint_t, part);

    return lh_terminal_sequence_write(writer, lh_char_map_nul, lh_addr_of(param), 1U, 'J');
}
