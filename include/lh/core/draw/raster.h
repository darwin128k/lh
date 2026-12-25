/**
 * @file raster.h
 * @brief Analytical scanline anti-aliased edge rasterizer into ::lh_draw_mask_t.
 *
 * Pure data brick without OS dependencies: flattens quadratic Bezier curves
 * into directed edges (::lh_draw_raster_edge_t) and rasterizes closed contours
 * using the non-zero winding rule into an 8-bit coverage ::lh_draw_mask_t
 * allocated inside a caller-owned ::lh_memory_arena_t.
 */

#ifndef LH_DRAW_RASTER_H
#define LH_DRAW_RASTER_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/draw/mask.h>
#include <lh/core/draw/raster/edge.h>
#include <lh/core/memory/arena.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/size.h>

/** @brief Maximum scanline width in pixels supported by ::lh_draw_raster_try_edges. */
#define LH_DRAW_RASTER_SCAN_MAX 512U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Flatten a quadratic Bezier curve `(x0,y0) -> (cx,cy) -> (x1,y1)` into
 *        @p segments directed edges appended to @p edges.
 */
lh_bool_t
lh_draw_raster_flatten_quad(lh_draw_raster_edge_t *edges, lh_usize_t *edge_count,
                            lh_usize_t max_edges, float x0, float y0, float cx, float cy, float x1,
                            float y1, int segments);

/**
 * @brief Rasterize @p edge_count directed @p edges into an 8-bit coverage @p out_mask.
 *
 * Allocates tightly-packed coverage bytes in @p arena and writes the integer
 * bounding origin (`floor(min_x)`, `floor(min_y)`) into @p out_left / @p out_top.
 * Empty edge sets succeed with a `0 x 0` mask.
 */
lh_bool_t
lh_draw_raster_try_edges(const lh_draw_raster_edge_t *edges, lh_usize_t edge_count,
                         lh_memory_arena_t *arena, lh_s32_t *out_left, lh_s32_t *out_top,
                         lh_draw_mask_t *out_mask);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_RASTER_H */
