/**
 * @file backend.h
 * @brief A backend that keeps the fills of a frame in an array.
 *
 * Fills an ::lh_draw_backend_t whose context is an ::lh_array_t of
 * ::lh_draw_fill_t: `begin` empties the array, `fill_rect` appends the fill
 * it gets. The machine (lh/core/draw/machine.h) plays a list into it once,
 * and the array holds the frame as placed, cut fills (behind a converter,
 * with their colours already turned):
 *
 *     machine -> converter -> fill backend -> array of fills
 *
 * The array is then drawn piece by piece on the real backend
 * (::lh_draw_pieces_try_play_fills) without reading the list again.
 *
 * The array is the host's: initialised for ::lh_draw_fill_t, with its own
 * allocator, and outliving the play. Appending may grow it; a growth that
 * fails is a checked failure (`fill_rect` has no way to report one), so a
 * host that must not fail reserves room for its frames
 * (::lh_array_reserve).
 */

#ifndef LH_DRAW_FILL_BACKEND_H
#define LH_DRAW_FILL_BACKEND_H

#include <lh/core/array.h>
#include <lh/core/draw/backend.h>
#include <lh/core/draw/fill.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The `begin` slot over an array of fills: empty it.
 *
 * Matches ::lh_draw_backend_begin_fn.
 *
 * @param context The ::lh_array_t of ::lh_draw_fill_t; must not be null.
 * @param damage  The region the frame redraws; not kept.
 */
lh_void
lh_draw_fill_backend_begin(lh_ptr context, const lh_math_rect_t *damage);

/**
 * @brief The `fill_rect` slot over an array of fills: append the fill of
 *        @p rect with @p color.
 *
 * Matches ::lh_draw_backend_fill_rect_fn. A growth of the array that fails
 * is a checked failure.
 *
 * @param context The ::lh_array_t of ::lh_draw_fill_t; must not be null.
 * @param rect    Rectangle to fill; copied.
 * @param color   The colour as it comes.
 */
lh_void
lh_draw_fill_backend_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color);

/**
 * @brief Fill @p backend with the slots over an array of fills: `begin` and
 *        `fill_rect`; it has no `end`.
 *
 * Pass the ::lh_array_t as the context.
 */
lh_void
lh_draw_fill_backend_init(lh_draw_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_FILL_BACKEND_H */
