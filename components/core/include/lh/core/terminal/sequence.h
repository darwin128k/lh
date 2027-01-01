/**
 * @file sequence.h
 * @brief One control sequence of a terminal: `ESC [`, numbers, and a letter.
 *
 * What terminals have understood since the VT100 (ECMA-48): a sequence among the text that
 * is not shown but moves the cursor, erases or changes the colour. The bricks beside this
 * one (`style.h`, `cursor.h`, `erase.h`) are names for the common ones.
 *
 * They go into any ::lh_io_writer_t and never ask who reads it. Whether that is a terminal
 * at all is the host's to know: behind an operating system `lh/os/terminal.h` says it, on a
 * serial line the program at the other end.
 *
 * A sequence is written in one piece and needs no heap and no 64-bit arithmetic, so a small
 * board can use it.
 */

#ifndef LH_TERMINAL_SEQUENCE_H
#define LH_TERMINAL_SEQUENCE_H

#include <lh/core/io/writer.h>

/**
 * @def LH_TERMINAL_SEQUENCE_PARAMS_MAX
 * @brief The most numbers in one sequence; a colour given as red, green and blue takes five.
 */
#define LH_TERMINAL_SEQUENCE_PARAMS_MAX 5U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Write one sequence.
 *
 * @param writer Where to.
 * @param mark   ::lh_char_map_question for a private mode, ::lh_char_map_nul for none.
 * @param params The numbers; read only when @p count is not `0`.
 * @param count  How many, at most ::LH_TERMINAL_SEQUENCE_PARAMS_MAX; checked by
 *               ::lh_assert_runtime_ifn.
 * @param letter What the sequence does.
 * @return ::lh_bool_true when it was written whole.
 */
lh_bool_t
lh_terminal_sequence_write(lh_io_writer_t *writer, lh_char_t mark, const lh_uint_t *params,
                           lh_usize_t count, lh_char_t letter);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TERMINAL_SEQUENCE_H */
