/**
 * @file pieces.h
 * @brief Play a display list over a damaged region one piece at a time.
 *
 * A frame need not be drawn whole. The damage, cut to the screen and grown
 * out to whole cells of a grid (::lh_draw_rect_round_out), is cut into
 * pieces. Two ways to draw them, the host's choice:
 *
 * - ::lh_draw_pieces_try_play: the machine plays the whole list once per
 *   piece, with the piece as its damage; chunks that miss the piece are
 *   skipped by their header. Needs no memory but the piece's; every command
 *   that meets several pieces is read, placed and cut once for each.
 * - ::lh_draw_pieces_try_play_fills: the machine plays the list once, over
 *   the whole region, into an array of fills (lh/core/draw/fill/backend.h);
 *   each row of pieces then takes the fills that meet it, and each piece
 *   draws those cut to itself. A command is read once however many pieces it
 *   meets; the price is the array, a fill per drawn command.
 *
 * The walk over the pieces is a brick of its own
 * (::lh_draw_pieces_try_get_region, ::lh_draw_pieces_get_first,
 * ::lh_draw_pieces_try_get_next), for a host that draws pieces another way.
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

#include <lh/core/array.h>
#include <lh/core/draw/fill.h>
#include <lh/core/draw/machine.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The region pieces cover: @p damage cut to @p screen and grown out
 *        to whole cells of @p cell (::lh_draw_rect_round_out).
 *
 * @param screen The whole screen. The region stays inside it only when it
 *               lies on the grid of @p cell.
 * @param damage Region to redraw.
 * @param cell   Size of the grid the region grows to: the smallest unit the
 *               backend redraws (`1 x 1` for pixels, `8 x 8` for 8x8 tiles).
 *               Width and height above `0`.
 * @param out    Receives the region.
 * @return ::lh_bool_false when @p damage misses @p screen (@p out is then
 *         unchanged); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_pieces_try_get_region(const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                              const lh_math_size_t *cell, lh_math_rect_t *out);

/**
 * @brief The first whole piece over @p region: the cell of the grid of
 *        @p piece (which starts at `(0, 0)`) that holds the region's top
 *        left corner.
 *
 * The piece is whole: cut it to the region to get what is drawn
 * (::lh_math_rect_intersection).
 *
 * @param region Not empty.
 * @param piece  Width and height above `0`.
 * @param whole  Receives the piece.
 */
lh_void
lh_draw_pieces_get_first(const lh_math_rect_t *region, const lh_math_size_t *piece,
                         lh_math_rect_t *whole);

/**
 * @brief Step @p whole to the next whole piece over @p region: to the right
 *        along its row, then back to the column of @p first one row down.
 *
 * Additions only: the grid was found once, by ::lh_draw_pieces_get_first
 * (rounding to it divides, which a CPU without a divider pays dearly for).
 *
 * @param region As for ::lh_draw_pieces_get_first.
 * @param first  The first piece, from ::lh_draw_pieces_get_first: its column
 *               and its size.
 * @param whole  @p first or a piece from this call; moved.
 * @return ::lh_bool_false when the last piece is passed (@p whole is then
 *         below the region); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_pieces_try_get_next(const lh_math_rect_t *region, const lh_math_rect_t *first,
                            lh_math_rect_t *whole);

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

/**
 * @brief Draw the fills of a frame on @p backend piece by piece over
 *        @p region.
 *
 * The fills are what the machine played into an array of fills over the
 * same region (lh/core/draw/fill/backend.h): cut to it, not empty. A row
 * gathers the fills by their rows of pixels alone, which is exact for fills
 * inside the region; any other fill is still cut to each piece, so nothing
 * is drawn outside a piece. Pieces go as for
 * ::lh_draw_pieces_try_play. For each row of pieces, the indices of the
 * fills that meet the row are gathered into @p band; each piece of the row
 * then gets `begin` with itself as the damage, `fill_rect` for each of
 * those fills that meets it, cut to it, in the order of the frame, and
 * `end`.
 *
 * @param backend The backend that keeps the pieces.
 * @param context Passed first into every slot of @p backend.
 * @param fills   The frame's fills; not null unless @p count is `0`.
 * @param count   How many fills.
 * @param region  The region the fills were played over
 *                (::lh_draw_pieces_try_get_region); not empty.
 * @param piece   Size of the largest piece; width and height above `0`.
 * @param band    An ::lh_array_t of ::lh_usize_t: room for the indices of one
 *                row, the host's (reserved, it does not grow while the
 *                frame's rows need no more).
 * @return ::lh_bool_false when @p backend is not complete
 *         (::lh_draw_backend_is_complete) or @p band cannot grow (pieces
 *         drawn before stay drawn); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_pieces_try_play_fills(const lh_draw_backend_t *backend, lh_ptr context,
                              const lh_draw_fill_t *fills, lh_usize_t count,
                              const lh_math_rect_t *region, const lh_math_size_t *piece,
                              lh_array_t *band);

/** @brief ::lh_draw_pieces_try_play, checked (::lh_runtime_error_code_not_accepted). */
lh_void
lh_draw_pieces_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                    const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                    const lh_math_size_t *cell, const lh_math_size_t *piece);

/** @brief ::lh_draw_pieces_try_play_fills, checked (::lh_runtime_error_code_not_accepted). */
lh_void
lh_draw_pieces_play_fills(const lh_draw_backend_t *backend, lh_ptr context,
                          const lh_draw_fill_t *fills, lh_usize_t count,
                          const lh_math_rect_t *region, const lh_math_size_t *piece,
                          lh_array_t *band);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_PIECES_H */
