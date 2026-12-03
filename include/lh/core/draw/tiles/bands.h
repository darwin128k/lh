/**
 * @file bands.h
 * @brief Draw a damaged region into tiles one band at a time.
 *
 * A screen of tiles does not need a copy of itself in RAM to be redrawn: the
 * damage, grown out to whole tiles, is cut into bands one tile high. For each
 * band the buffer is cleared to index 0, the machine plays the whole list
 * with the band as its damage (chunks that miss the band are skipped by their
 * header), and the band is handed over (::lh_draw_tiles_bands_fn). The
 * buffer needs only one band: ::lh_draw_tiles_bands_get_size_of_bytes.
 *
 * Every pixel of a handed-over band is drawn anew, so the band can replace
 * those tiles on screen whole. Index 0 is what the list leaves uncovered (on
 * the Mega Drive, the backdrop).
 */

#ifndef LH_DRAW_TILES_BANDS_H
#define LH_DRAW_TILES_BANDS_H

#include <lh/core/draw/machine.h>
#include <lh/core/draw/tiles/bands/fn.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Bytes a band buffer needs for a screen @p screen_width pixels wide:
 *        one row of tiles across it.
 */
lh_usize_t
lh_draw_tiles_bands_get_size_of_bytes(lh_math_scalar_t screen_width);

/**
 * @brief Redraw @p damage of @p screen into @p tiles band by band.
 *
 * @param tiles    The band buffer: at least
 *                 ::lh_draw_tiles_bands_get_size_of_bytes of the screen
 *                 width, with its palette. Its area is set for each band.
 * @param machine  Machine bound to a tiles backend (lh/core/draw/tiles/backend.h)
 *                 whose context is @p tiles.
 * @param data     The display list; not null unless @p size is `0`.
 * @param size     Bytes of the list.
 * @param screen   The whole screen, on the tile grid, not negative.
 * @param damage   Region to redraw; cut to @p screen and grown to whole tiles.
 * @param ready    Called once per band, top to bottom; must not be null.
 * @param context  Passed first into @p ready.
 * @return ::lh_bool_false when the machine refuses the list (bands drawn
 *         before stay handed over); ::lh_bool_true otherwise, also when the
 *         damage misses the screen (nothing is called then).
 */
lh_bool_t
lh_draw_tiles_bands_try_play(lh_draw_tiles_t *tiles, lh_draw_machine_t *machine,
                             const lh_byte_t *data, lh_usize_t size, const lh_math_rect_t *screen,
                             const lh_math_rect_t *damage, lh_draw_tiles_bands_fn *ready,
                             lh_ptr context);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_TILES_BANDS_H */
