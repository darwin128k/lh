/**
 * @file bands.h
 * @brief Play a display list over a damaged region one band at a time.
 *
 * A device with little memory need not keep a copy of the whole screen to
 * redraw it. The damage, cut to the screen and grown out to whole cells of a
 * grid (::lh_draw_rect_round_out), is cut into bands one cell high. The
 * machine plays the whole list once per band, with the band as its damage:
 * chunks that miss the band are skipped by their header.
 *
 * Bands use only the backend contract: the backend gets each band as the
 * damage of its `begin` and keeps the drawn band at its `end`. So a backend
 * that draws into a buffer one band high (a strip of tiles, a few lines of
 * a display that is written line by line) needs no more memory than that,
 * and hands the band on before the next one overwrites it.
 *
 * The grid and the band height are the caller's: the cell of a tile device,
 * or a cell one pixel wide and a few lines high.
 */

#ifndef LH_DRAW_BANDS_H
#define LH_DRAW_BANDS_H

#include <lh/core/draw/machine.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Redraw @p damage of @p screen band by band on @p self.
 *
 * Bands go top to bottom; every band is played as a whole frame
 * (::lh_draw_machine_try_play), with `begin` and `end` on the backend.
 *
 * @param self   The machine, bound to the backend that keeps the bands.
 * @param data   The display list; not null unless @p size is `0`.
 * @param size   Bytes of the list.
 * @param screen The whole screen. Bands stay inside it only when it lies on
 *               the grid of @p cell.
 * @param damage Region to redraw; cut to @p screen and grown to the grid.
 * @param cell   Size of one grid cell; its height is the band's. Width and
 *               height above `0`.
 * @return ::lh_bool_false when the machine refuses the list (bands played
 *         before stay drawn); ::lh_bool_true otherwise, also when the damage
 *         misses the screen (nothing is played then).
 */
lh_bool_t
lh_draw_bands_try_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                       const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                       const lh_math_size_t *cell);

/** @brief ::lh_draw_bands_try_play, checked (::lh_runtime_error_code_not_accepted). */
lh_void
lh_draw_bands_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                   const lh_math_rect_t *screen, const lh_math_rect_t *damage,
                   const lh_math_size_t *cell);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_BANDS_H */
