/**
 * @file fields.h
 * @brief Members of ::lh_ui_grid_t.
 */

#ifndef LH_UI_GRID_FIELDS_H
#define LH_UI_GRID_FIELDS_H

/**
 * @def lh_ui_grid_fields
 * @brief Column count, outer padding, horizontal/vertical cell gaps, and
 *        optional fixed row height (`0` to size each row from its items).
 *
 * @param size_type   ::lh_usize_t.
 * @param scalar_type ::lh_math_scalar_t.
 */
#define lh_ui_grid_fields(size_type, scalar_type)                                                  \
    size_type columns;                                                                             \
    scalar_type padding;                                                                           \
    scalar_type gap_x;                                                                             \
    scalar_type gap_y;                                                                             \
    scalar_type row_height

#endif /* LH_UI_GRID_FIELDS_H */
