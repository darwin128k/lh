#include <lh/core/terminal/sequence.h>

#include <lh/core/assert.h>
#include <lh/core/char/map.h>
#include <lh/core/str/format/uint.h>

/** `ESC`, `[`, the mark and the letter, and every number with a semicolon. */
#define LH_TERMINAL_SEQUENCE_SIZE_MAX                                                              \
    (4U + LH_TERMINAL_SEQUENCE_PARAMS_MAX * (LH_STR_FORMAT_UINT_DIGITS_MAX + 1U))

lh_bool_t
lh_terminal_sequence_write(lh_io_writer_t *writer, lh_char_t mark, const lh_uint_t *params,
                           lh_usize_t count, lh_char_t letter)
{
    lh_char_t text[LH_TERMINAL_SEQUENCE_SIZE_MAX];
    lh_usize_t size = 0U;

    lh_assert_runtime_ifn(count <= LH_TERMINAL_SEQUENCE_PARAMS_MAX,
                          lh_runtime_error_code_invalid_argument);
    text[size++] = lh_char_map_esc;
    text[size++] = lh_char_map_lbracket;
    if (mark != lh_char_map_nul)
    {
        text[size++] = mark;
    }
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        if (i > 0U)
        {
            text[size++] = lh_char_map_semicolon;
        }
        size += lh_str_ptr_format_uint(params[i], text + size, sizeof(text) - size);
    }
    text[size++] = letter;
    return lh_io_writer_write_all(writer, text, size);
}
