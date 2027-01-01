#include <lh/core/terminal/style.h>

#include <lh/core/assert.h>
#include <lh/core/char/map.h>

/** How many colours there are before the bright ones begin. */
#define LH_TERMINAL_STYLE_COLORS 8U

/** SGR: the first colour of the text, and the first bright one. */
#define LH_TERMINAL_STYLE_FOREGROUND 30U
#define LH_TERMINAL_STYLE_FOREGROUND_BRIGHT 90U

/** SGR: a background is ten above the same foreground. */
#define LH_TERMINAL_STYLE_BACKGROUND_OFFSET 10U

lh_bool_t
lh_terminal_style_write(lh_io_writer_t *writer, lh_uint_t code)
{
    return lh_terminal_sequence_write(writer, lh_char_map_nul, lh_addr_of(code), 1U, 'm');
}

lh_uint_t
lh_terminal_style_get_color_code(lh_terminal_style_color_t color)
{
    const lh_uint_t index = lh_cast_static(lh_uint_t, color);

    lh_assert_runtime_ifn(index < 2U * LH_TERMINAL_STYLE_COLORS,
                          lh_runtime_error_code_invalid_argument);
    return index < LH_TERMINAL_STYLE_COLORS
               ? LH_TERMINAL_STYLE_FOREGROUND + index
               : LH_TERMINAL_STYLE_FOREGROUND_BRIGHT + index - LH_TERMINAL_STYLE_COLORS;
}

lh_bool_t
lh_terminal_style_set_foreground(lh_io_writer_t *writer, lh_terminal_style_color_t color)
{
    return lh_terminal_style_write(writer, lh_terminal_style_get_color_code(color));
}

lh_bool_t
lh_terminal_style_set_background(lh_io_writer_t *writer, lh_terminal_style_color_t color)
{
    return lh_terminal_style_write(writer, lh_terminal_style_get_color_code(color) +
                                               LH_TERMINAL_STYLE_BACKGROUND_OFFSET);
}

lh_bool_t
lh_terminal_style_add_attribute(lh_io_writer_t *writer, lh_terminal_style_attribute_t attribute)
{
    return lh_terminal_style_write(writer, lh_cast_static(lh_uint_t, attribute));
}

lh_bool_t
lh_terminal_style_reset(lh_io_writer_t *writer)
{
    return lh_terminal_style_write(writer, 0U);
}
