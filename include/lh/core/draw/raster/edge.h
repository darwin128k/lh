/**
 * @file edge.h
 * @brief Directed polygon edge for scanline rasterization: ::lh_draw_raster_edge_t.
 */

#ifndef LH_DRAW_RASTER_EDGE_H
#define LH_DRAW_RASTER_EDGE_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/draw/raster/edge/fields.h>
#include <lh/core/void.h>

/**
 * @struct lh_draw_raster_edge
 * @brief Directed segment `(x0, y0) -> (x1, y1)` in pixel coordinates.
 */
struct lh_draw_raster_edge
{
    /** Members: ::lh_draw_raster_edge_fields. */
    lh_draw_raster_edge_fields(float);
};

/** @copybrief lh_draw_raster_edge */
typedef struct lh_draw_raster_edge lh_draw_raster_edge_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Start X coordinate of @p self. */
float
lh_draw_raster_edge_get_x0(const lh_draw_raster_edge_t *self);

/** @brief Store start X coordinate of @p self. */
lh_void
lh_draw_raster_edge_set_x0(lh_draw_raster_edge_t *self, float x0);

/** @brief Start Y coordinate of @p self. */
float
lh_draw_raster_edge_get_y0(const lh_draw_raster_edge_t *self);

/** @brief Store start Y coordinate of @p self. */
lh_void
lh_draw_raster_edge_set_y0(lh_draw_raster_edge_t *self, float y0);

/** @brief End X coordinate of @p self. */
float
lh_draw_raster_edge_get_x1(const lh_draw_raster_edge_t *self);

/** @brief Store end X coordinate of @p self. */
lh_void
lh_draw_raster_edge_set_x1(lh_draw_raster_edge_t *self, float x1);

/** @brief End Y coordinate of @p self. */
float
lh_draw_raster_edge_get_y1(const lh_draw_raster_edge_t *self);

/** @brief Store end Y coordinate of @p self. */
lh_void
lh_draw_raster_edge_set_y1(lh_draw_raster_edge_t *self, float y1);

/** @brief Initialize @p self with segment `(x0, y0) -> (x1, y1)`. */
lh_void
lh_draw_raster_edge_init(lh_draw_raster_edge_t *self, float x0, float y0, float x1, float y1);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_RASTER_EDGE_H */
