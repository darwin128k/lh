/**
 * @file pieces.h
 * @brief Play a display list over a damaged region one piece at a time.
 *
 * A frame need not be drawn whole. The damage, cut to the screen and grown
 * out to whole cells of a grid (::lh_draw_rect_round_out), is cut into
 * pieces, and the machine plays the whole list once per piece, with the
 * piece as its damage: chunks that miss the piece are skipped by their
 * header.
 *
 * Pieces use only the backend contract: the backend gets each piece as the
 * damage of its `begin` and keeps the drawn piece at its `end`. What that
 * buys is the host's choice:
 *
 * - memory: a buffer of one piece instead of a copy of the screen;
 * - the processor's cache: a small piece stays in it while commands draw
 *   over the same pixels again;
 * - later, pieces drawn on several threads or kept for reuse.
 *
 * The shape is a parameter, not a mode. A piece as wide as the screen and
 * one cell high is a line; `64 x 64` is a square tile; a piece the size of
 * the screen is the whole frame at once. Which one is fastest is measured,
 * not assumed.
 */

#ifndef LH_DRAW_PIECES_H
#define LH_DRAW_PIECES_H

#include <lh/core/draw/machine.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Redraw @p damage of @p screen piece by piece on @p self.
 *
 * The region is @p damage cut to @p screen and grown to the grid of
 * @p cell. Pieces lie on the grid of @p piece, which starts at `(0, 0)`, and
 * are cut to the region, so a piece on its edge is smaller. They go row by
 * row from the top, left to right in a row; every piece is played as a whole
 * frame (::lh_draw_machine_try_play), with `begin` and `end` on the backend.
 *
 * @param self   The machine, bound to the backend that keeps the pieces.
 * @param data   The display list; not null unless @p size is `0`.
 * @param size   Bytes of the list.
 * @param screen The whole screen. The region stays inside it only when it
 *               lies on the grid of @p cell.
 * @param damage Region to redraw.
 * @param cell   Size of the grid the region grows to: the smallest unit the
 *               backend redraws (`1 x 1` for pixels, `8 x 8` for 8x8 tiles).
 *               Width and height above `0`.
 * @param piece  Size of the largest piece; a multiple of @p cell, so pieces
 *               are cut on cell lines. Width and height above `0`.
 * @return ::lh_bool_false when the machine refuses the list (pieces played
 *         before stay drawn); ::lh_bool_true otherwise, also when the damage
 *         misses the screen (nothing is played then).
 */
lh_bool_t
lh_draw_pieces_try_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                        const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                        const lh_math_size_t *cell, const lh_math_size_t *piece);

/** @brief ::lh_draw_pieces_try_play, checked (::lh_runtime_error_code_not_accepted). */
lh_void
lh_draw_pieces_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                    const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                    const lh_math_size_t *cell, const lh_math_size_t *piece);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_PIECES_H */
