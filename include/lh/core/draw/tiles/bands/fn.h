/**
 * @file fn.h
 * @brief Function type ::lh_draw_tiles_bands_fn.
 */

#ifndef LH_DRAW_TILES_BANDS_FN_H
#define LH_DRAW_TILES_BANDS_FN_H

#include <lh/core/draw/tiles.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_draw_tiles_bands_fn
 * @brief One band of tiles is drawn: take it before the next one overwrites it.
 *
 * On a Mega Drive this queues the tiles for DMA into VRAM; in a test it
 * copies them out.
 *
 * @param context The caller's context.
 * @param tiles   The band: its area is the drawn tiles, in list coordinates,
 *                one tile high. Valid only during the call.
 */
typedef lh_void(lh_draw_tiles_bands_fn)(lh_ptr context, const lh_draw_tiles_t *tiles);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_TILES_BANDS_FN_H */
