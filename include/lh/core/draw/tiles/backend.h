/**
 * @file backend.h
 * @brief A buffer of 4-bit tiles as a backend of the machine.
 *
 * Fills an ::lh_draw_backend_t with the tiles' own calls, so the machine
 * (lh/core/draw/machine.h) plays a display list into tiles. The context of
 * the table is the ::lh_draw_tiles_t. No `begin`, no `end`: what to do with
 * the tiles (upload them) is the caller's (lh/core/draw/tiles/bands.h).
 */

#ifndef LH_DRAW_TILES_BACKEND_H
#define LH_DRAW_TILES_BACKEND_H

#include <lh/core/draw/backend.h>
#include <lh/core/draw/tiles.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The `fill_rect` slot over tiles: ::lh_draw_tiles_fill_rect_color.
 *
 * Matches ::lh_draw_backend_fill_rect_fn.
 *
 * @param context The ::lh_draw_tiles_t; must not be null.
 * @param rect    Rectangle to fill.
 * @param color   `0xRRGGBBAA`.
 */
lh_void
lh_draw_tiles_backend_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color);

/**
 * @brief Fill @p backend with the tiles' slots: `fill_rect`, no `begin`, no
 *        `end`.
 *
 * Pass the ::lh_draw_tiles_t as the context when binding the machine.
 */
lh_void
lh_draw_tiles_backend_init(lh_draw_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_TILES_BACKEND_H */
