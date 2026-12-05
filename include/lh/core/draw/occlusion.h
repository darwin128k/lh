/**
 * @file occlusion.h
 * @brief Draw the fills of a frame without the pixels later fills cover.
 *
 * A frame's fills are drawn in order, so a fill that lies under an opaque fill
 * drawn after it is painted twice: once by itself, once by the fill over it.
 * This brick takes those pixels out before they are drawn.
 *
 *     machine -> fill backend -> fills -> occlusion -> backend
 *
 * ::lh_draw_occlusion_get_visible answers what is left of one fill once every
 * opaque fill after it is taken out; ::lh_draw_occlusion_try_play draws the
 * whole array on a backend, each fill as its visible parts. The order of the
 * frame is kept, so a fill that blends still blends with what was drawn
 * before it; only pixels an opaque fill is going to cover anyway are skipped.
 * The picture is the one the fills draw without this brick, pixel for pixel.
 *
 * Opacity is read from the colour (::lh_draw_color_is_opaque): a fill that is
 * not opaque hides nothing, so it is drawn whole, and nothing is taken out
 * from the fills before it.
 *
 * A cover is applied only when it takes more than half of the fill
 * (::lh_draw_occlusion_is_more_than_half_of). A cut that leaves most of a fill
 * behind costs more rectangles, and more rows, than the pixels it saves: the
 * reference rasterizer pays for a fill by its rows and by the bytes it writes,
 * so a strip a few pixels wide is the dearest way to draw a few pixels. What
 * is drawn is then a little more than the exact visible part, and the picture
 * is the same.
 *
 * What is left of a fill is a set of rectangles, and the exact set can be
 * larger than the room the caller gives. When the room runs out a part is left
 * whole instead of being cut: the picture stays the same and the saving gets
 * smaller. A part is never dropped.
 *
 * Every later opaque fill is tried against the fill's rectangle, so a frame of
 * `n` fills costs about `n * n / 2` tests of two rectangles: cheap for the tens
 * of fills of a screen, and a reason to draw a huge frame piece by piece
 * (lh/core/draw/pieces.h).
 */

#ifndef LH_DRAW_OCCLUSION_H
#define LH_DRAW_OCCLUSION_H

#include <lh/core/draw/backend.h>
#include <lh/core/draw/fill.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief True when @p taken is more than half of @p whole's area: the test
 *        that says a cut pays.
 *
 * A cover is applied to a fill only when it takes more of the fill than it
 * leaves (see the file's brief). An empty rectangle is never more than half
 * of anything.
 *
 * @param taken The part a cover takes out of @p whole (their intersection);
 *              not null.
 * @param whole The whole the part is taken from; not null.
 * @return ::lh_bool_true when the area of @p taken is more than half the area
 *         of @p whole; ::lh_bool_false otherwise, and when either is empty.
 */
lh_bool_t
lh_draw_occlusion_is_more_than_half_of(const lh_math_rect_t *taken, const lh_math_rect_t *whole);

/**
 * @brief Cut each rectangle in @p parts[0..@p count-1] by @p cover, keeping at
 *        most @p capacity rectangles in @p parts.
 *
 * Parts that miss @p cover stay unchanged; parts hidden completely disappear;
 * when a cut needs more slots than @p capacity leaves, that part stays whole so
 * nothing visible is ever dropped.
 *
 * @param parts    Array of non-overlapping rectangles; not null unless
 *                 @p capacity is `0`.
 * @param count    Number of rectangles currently in @p parts (at most @p capacity).
 * @param capacity Maximum number of rectangles @p parts can hold.
 * @param cover    Opaque cover to subtract from each part.
 * @return New number of rectangles in @p parts (`0` .. @p capacity).
 */
lh_usize_t
lh_draw_occlusion_cut_by(lh_math_rect_t *parts, lh_usize_t count, lh_usize_t capacity,
                         const lh_math_rect_t *cover);

/**
 * @brief What is left of the fill @p fills[@p index] once the opaque fills
 *        after it are taken out: rectangles in @p out.
 *
 * The rectangles do not overlap each other and never lie outside the fill.
 * Together they are the part of the fill that no later opaque fill covers,
 * less the covers that take too little of the fill to be worth cutting (see
 * the file's brief) and, when the room ran out, more than that part — never
 * less.
 *
 * @param fills    The frame's fills, in the order they are drawn; not null
 *                 unless @p count is `0`. Not kept.
 * @param count    How many fills.
 * @param index    Which fill to cut. An index past the end leaves nothing.
 * @param out      Room for @p capacity rectangles; not null unless
 *                 @p capacity is `0`. Not kept.
 * @param capacity How many rectangles @p out has room for. A fill that needs
 *                 more keeps a part whole; `0` leaves nothing.
 * @return How many rectangles were written: `0` when the fill is empty or
 *         nothing of it is left, `1` when no cover is applied to it, up to
 *         @p capacity otherwise.
 */
lh_usize_t
lh_draw_occlusion_get_visible(const lh_draw_fill_t *fills, lh_usize_t count, lh_usize_t index,
                              lh_math_rect_t *out, lh_usize_t capacity);

/**
 * @brief Draw @p count fills on @p backend, each as the part later opaque
 *        fills leave of it.
 *
 * Every fill is drawn in the order of the frame, through the `fill_rect` slot,
 * once for each of its visible parts (::lh_draw_occlusion_get_visible), kept
 * in @p parts. `begin` and `end` are not called: the damage is the host's (the
 * machine already cut the fills to it), and a host that draws pieces calls
 * them per piece itself.
 *
 * @param backend  The backend to draw on; must be complete
 *                 (::lh_draw_backend_is_complete).
 * @param context  Passed first into every slot of @p backend.
 * @param fills    The frame's fills, in the order they are drawn; not null
 *                 unless @p count is `0`. Not kept.
 * @param count    How many fills.
 * @param parts    Room for the parts of one fill; not null unless @p capacity
 *                 is `0`. Not kept.
 * @param capacity How many rectangles @p parts has room for; above `0` when
 *                 @p count is.
 * @return ::lh_bool_false when @p backend is not complete or there is no room
 *         for a part (nothing is drawn then); ::lh_bool_true otherwise.
 */
lh_bool_t
lh_draw_occlusion_try_play(const lh_draw_backend_t *backend, lh_ptr context,
                           const lh_draw_fill_t *fills, lh_usize_t count, lh_math_rect_t *parts,
                           lh_usize_t capacity);

/** @brief ::lh_draw_occlusion_try_play, checked (::lh_runtime_error_code_not_accepted). */
lh_void
lh_draw_occlusion_play(const lh_draw_backend_t *backend, lh_ptr context,
                       const lh_draw_fill_t *fills, lh_usize_t count, lh_math_rect_t *parts,
                       lh_usize_t capacity);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_OCCLUSION_H */
