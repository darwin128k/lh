/**
 * @file grid_layout.h
 * @brief ::lh_ui_grid_layout_t — place children into a row-major column grid.
 *
 * The available width is split across a fixed number of columns by default;
 * per-column widths, per-child column spans and per-row heights are optional.
 * Without explicit row heights the tallest preferred child sets every row's
 * height. Collapsed children do not consume cells but still occupy a span-array
 * entry. Child sizes and alignment respect optional layout constraints.
 *
 * The level-one field accessors expose unchecked storage for component
 * composition and do not invalidate layout. Applications should use the
 * validating configuration operations below.
 */

#ifndef LH_UI_GRID_LAYOUT_H
#define LH_UI_GRID_LAYOUT_H

#include <lh/ui/grid/layout/fields.h>
#include <lh/ui/layout/alignment.h>
#include <lh/ui/object.h>

typedef struct lh_ui_grid_layout
{
    lh_ui_grid_layout_fields(lh_ui_object_t, lh_u8_t, lh_ui_layout_alignment_t, lh_u16_t,
                             const lh_u16_t *, lh_u8_t, const lh_u8_t *, const lh_u16_t *);
} lh_ui_grid_layout_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Embedded object to attach to a parent or use as a scene root. */
lh_ui_object_t *
lh_ui_grid_layout_get_object_mut(lh_ui_grid_layout_t *self);

/** @brief Number of columns stored by the grid. */
lh_u8_t
lh_ui_grid_layout_get_column_count(const lh_ui_grid_layout_t *self);

/** @brief Borrowed fixed column widths; null means equal-width columns. */
const lh_u16_t *
lh_ui_grid_layout_get_column_widths(const lh_ui_grid_layout_t *self);

/** @brief Number of configured column widths; zero means equal-width columns. */
lh_u8_t
lh_ui_grid_layout_get_column_width_count(const lh_ui_grid_layout_t *self);

/** @brief Borrowed per-child column spans; null means every child spans one column. */
const lh_u8_t *
lh_ui_grid_layout_get_column_spans(const lh_ui_grid_layout_t *self);

/** @brief Number of configured spans; additional children default to one column. */
lh_u8_t
lh_ui_grid_layout_get_column_span_count(const lh_ui_grid_layout_t *self);

/** @brief Borrowed fixed row heights; unlisted rows use the default height. */
const lh_u16_t *
lh_ui_grid_layout_get_row_heights(const lh_ui_grid_layout_t *self);

/** @brief Number of configured row heights. */
lh_u8_t
lh_ui_grid_layout_get_row_height_count(const lh_ui_grid_layout_t *self);

/** @brief Horizontal gap between cells. */
lh_u16_t
lh_ui_grid_layout_get_column_gap(const lh_ui_grid_layout_t *self);

/** @brief Vertical gap between rows. */
lh_u16_t
lh_ui_grid_layout_get_row_gap(const lh_ui_grid_layout_t *self);

/** @brief Top inner spacing. */
lh_u16_t
lh_ui_grid_layout_get_padding_top(const lh_ui_grid_layout_t *self);

/** @brief Right inner spacing. */
lh_u16_t
lh_ui_grid_layout_get_padding_right(const lh_ui_grid_layout_t *self);

/** @brief Bottom inner spacing. */
lh_u16_t
lh_ui_grid_layout_get_padding_bottom(const lh_ui_grid_layout_t *self);

/** @brief Left inner spacing. */
lh_u16_t
lh_ui_grid_layout_get_padding_left(const lh_ui_grid_layout_t *self);

/** @brief Horizontal alignment within a cell. */
lh_ui_layout_alignment_t
lh_ui_grid_layout_get_horizontal_alignment(const lh_ui_grid_layout_t *self);

/** @brief Vertical alignment within a row. */
lh_ui_layout_alignment_t
lh_ui_grid_layout_get_vertical_alignment(const lh_ui_grid_layout_t *self);

/** @brief Store the number of columns without resetting other layout policy. */
void
lh_ui_grid_layout_set_column_count(lh_ui_grid_layout_t *self, lh_u8_t column_count);

/** @brief Replace borrowed column widths. */
void
lh_ui_grid_layout_set_column_widths(lh_ui_grid_layout_t *self, const lh_u16_t *column_widths);

/** @brief Store the number of borrowed column widths. */
void
lh_ui_grid_layout_set_column_width_count(lh_ui_grid_layout_t *self, lh_u8_t column_width_count);

/** @brief Replace borrowed per-child column spans. */
void
lh_ui_grid_layout_set_column_spans(lh_ui_grid_layout_t *self, const lh_u8_t *column_spans);

/** @brief Store the number of borrowed per-child spans. */
void
lh_ui_grid_layout_set_column_span_count(lh_ui_grid_layout_t *self, lh_u8_t column_span_count);

/** @brief Replace borrowed per-row heights. */
void
lh_ui_grid_layout_set_row_heights(lh_ui_grid_layout_t *self, const lh_u16_t *row_heights);

/** @brief Store the number of borrowed row heights. */
void
lh_ui_grid_layout_set_row_height_count(lh_ui_grid_layout_t *self, lh_u8_t row_height_count);

/** @brief Store horizontal alignment. */
void
lh_ui_grid_layout_set_horizontal_alignment(lh_ui_grid_layout_t *self,
                                           lh_ui_layout_alignment_t alignment);

/** @brief Store vertical alignment. */
void
lh_ui_grid_layout_set_vertical_alignment(lh_ui_grid_layout_t *self,
                                         lh_ui_layout_alignment_t alignment);

/** @brief Store horizontal cell gap. */
void
lh_ui_grid_layout_set_column_gap(lh_ui_grid_layout_t *self, lh_u16_t column_gap);

/** @brief Store vertical row gap. */
void
lh_ui_grid_layout_set_row_gap(lh_ui_grid_layout_t *self, lh_u16_t row_gap);

/** @brief Store top inner spacing. */
void
lh_ui_grid_layout_set_padding_top(lh_ui_grid_layout_t *self, lh_u16_t padding_top);

/** @brief Store right inner spacing. */
void
lh_ui_grid_layout_set_padding_right(lh_ui_grid_layout_t *self, lh_u16_t padding_right);

/** @brief Store bottom inner spacing. */
void
lh_ui_grid_layout_set_padding_bottom(lh_ui_grid_layout_t *self, lh_u16_t padding_bottom);

/** @brief Store left inner spacing. */
void
lh_ui_grid_layout_set_padding_left(lh_ui_grid_layout_t *self, lh_u16_t padding_left);

/** @brief Number of row-major columns; always at least one. */
lh_u8_t
lh_ui_grid_layout_get_columns(const lh_ui_grid_layout_t *self);

/** @brief Initialize a detached grid with a fixed column count. */
void
lh_ui_grid_layout_init(lh_ui_grid_layout_t *self, const lh_ui_rect_t *bounds, lh_u8_t columns);

/**
 * @brief Set the number of columns; zero is ignored.
 * Changing the count clears custom column widths, spans, and row heights.
 */
void
lh_ui_grid_layout_set_columns(lh_ui_grid_layout_t *self, lh_u8_t columns);

/**
 * @brief Borrow fixed pixel widths for each column; zero entries share remaining width.
 *
 * The array must contain exactly one entry per column and remains borrowed and
 * immutable while bound. Pass null and zero to restore equal-width columns.
 * Fixed columns may leave unused space or overflow the available width.
 * @return false when the pointer/count pair is invalid.
 */
lh_bool_t
lh_ui_grid_layout_try_set_column_widths(lh_ui_grid_layout_t *self, const lh_u16_t *widths,
                                        lh_u8_t count);

/**
 * @brief Borrow column spans in child insertion order; zero entries default to one.
 *
 * Collapsed children still occupy an entry so the remaining placements stay
 * stable. Entries beyond the array default to one. Each nonzero span must not
 * exceed the current column count. The array remains borrowed and immutable
 * while bound; pass null and zero to clear it.
 * @return false when the pointer/count pair or an entry is invalid.
 */
lh_bool_t
lh_ui_grid_layout_try_set_column_spans(lh_ui_grid_layout_t *self, const lh_u8_t *spans,
                                       lh_u8_t count);

/**
 * @brief Borrow fixed pixel heights by row; unlisted rows use the default height.
 *
 * The array remains borrowed and immutable while bound. Pass null and zero to
 * restore a common height derived from the tallest preferred child.
 * @return false when the pointer/count pair is invalid.
 */
lh_bool_t
lh_ui_grid_layout_try_set_row_heights(lh_ui_grid_layout_t *self, const lh_u16_t *heights,
                                      lh_u8_t count);

/** @brief Set the horizontal and vertical gaps between cells. */
void
lh_ui_grid_layout_set_gap(lh_ui_grid_layout_t *self, lh_u16_t column_gap, lh_u16_t row_gap);

/** @brief Set horizontal and vertical alignment; invalid values are ignored. */
void
lh_ui_grid_layout_set_alignment(lh_ui_grid_layout_t *self, lh_ui_layout_alignment_t horizontal,
                                lh_ui_layout_alignment_t vertical);

/** @brief Set inner spacing in top, right, bottom, left order. */
void
lh_ui_grid_layout_set_padding(lh_ui_grid_layout_t *self, lh_u16_t top, lh_u16_t right,
                              lh_u16_t bottom, lh_u16_t left);

/**
 * @brief The height of row @p row: its entry in the row height table when there is
 *        one, @p default_height otherwise.
 * @param self           The grid.
 * @param row            The row.
 * @param default_height The height without an entry.
 */
lh_u32_t
lh_ui_grid_layout_get_row_height(const lh_ui_grid_layout_t *self, lh_u32_t row,
                                 lh_u32_t default_height);

/** @brief Arrange the direct children of the layout. */
void
lh_ui_grid_layout_arrange(lh_ui_object_t *object);

/** @brief Apply this container's layout to its direct children. */
void
lh_ui_grid_layout_apply(lh_ui_grid_layout_t *self);

LH_COMPILER_EXTERN_C_END

#endif
