/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_raster_edge_t.
 */

#ifndef LH_DRAW_RASTER_EDGE_FIELDS_H
#define LH_DRAW_RASTER_EDGE_FIELDS_H

/**
 * @def lh_draw_raster_edge_fields(coord_type)
 * @brief Directed line segment `(x0, y0) -> (x1, y1)` for scanline rasterization.
 */
#define lh_draw_raster_edge_fields(coord_type)                                                     \
    coord_type x0;                                                                                 \
    coord_type y0;                                                                                 \
    coord_type x1;                                                                                 \
    coord_type y1

#endif /* LH_DRAW_RASTER_EDGE_FIELDS_H */
