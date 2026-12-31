/**
 * @file grid.h
 * @brief Non-owning uniform-column grid layout over ::lh_ui_widget_t: ::lh_ui_grid_t.
 *
 * Measures and arranges a caller-owned array of ::lh_ui_widget_t items into
 * @p columns equal-width columns with outer @p padding and cell gaps
 * (@p gap_x, @p gap_y). Owns no widgets and allocates no memory.
 */

#ifndef LH_UI_GRID_H
#define LH_UI_GRID_H

#include <lh/ui/grid/fields.h>
#include <lh/ui/widget.h>

/** @copybrief lh_ui_grid */
typedef struct lh_ui_grid lh_ui_grid_t;

/**
 * @struct lh_ui_grid
 * @brief Grid layout parameters (columns, padding, gaps, optional row height).
 */
struct lh_ui_grid
{
    /** Members: ::lh_ui_grid_fields. */
    lh_ui_grid_fields(lh_usize_t, lh_math_scalar_t);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Number of columns (`>= 1`). */
lh_usize_t
lh_ui_grid_get_columns(const lh_ui_grid_t *self);

/** @brief Store number of columns (`>= 1`). */
lh_void
lh_ui_grid_set_columns(lh_ui_grid_t *self, lh_usize_t columns);

/** @brief Outer padding in pixels. */
lh_math_scalar_t
lh_ui_grid_get_padding(const lh_ui_grid_t *self);

/** @brief Store outer padding in pixels. */
lh_void
lh_ui_grid_set_padding(lh_ui_grid_t *self, lh_math_scalar_t padding);

/** @brief Horizontal spacing between columns in pixels. */
lh_math_scalar_t
lh_ui_grid_get_gap_x(const lh_ui_grid_t *self);

/** @brief Store horizontal spacing between columns in pixels. */
lh_void
lh_ui_grid_set_gap_x(lh_ui_grid_t *self, lh_math_scalar_t gap_x);

/** @brief Vertical spacing between rows in pixels. */
lh_math_scalar_t
lh_ui_grid_get_gap_y(const lh_ui_grid_t *self);

/** @brief Store vertical spacing between rows in pixels. */
lh_void
lh_ui_grid_set_gap_y(lh_ui_grid_t *self, lh_math_scalar_t gap_y);

/** @brief Fixed row height in pixels, or `0` when rows size from items. */
lh_math_scalar_t
lh_ui_grid_get_row_height(const lh_ui_grid_t *self);

/** @brief Store fixed row height in pixels (`0` for auto). */
lh_void
lh_ui_grid_set_row_height(lh_ui_grid_t *self, lh_math_scalar_t row_height);

/** @brief Initialize @p self with @p columns, @p padding, @p gap_x, @p gap_y and @p row_height. */
lh_void
lh_ui_grid_init(lh_ui_grid_t *self, lh_usize_t columns, lh_math_scalar_t padding,
                lh_math_scalar_t gap_x, lh_math_scalar_t gap_y, lh_math_scalar_t row_height);

/**
 * @brief Measure the combined desired size of @p count @p widgets in the grid
 *        within @p available into @p out_desired.
 */
lh_void
lh_ui_grid_measure(const lh_ui_grid_t *self, const lh_ui_widget_t *widgets, lh_usize_t count,
                   const lh_math_size_t *available, lh_math_size_t *out_desired);

/**
 * @brief Arrange @p count @p widgets into columns and rows inside @p bounds.
 */
lh_void
lh_ui_grid_arrange(const lh_ui_grid_t *self, lh_ui_widget_t *widgets, lh_usize_t count,
                   const lh_math_rect_t *bounds);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_GRID_H */
