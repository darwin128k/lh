/**
 * @file grid.c
 * @brief Non-owning uniform-column grid layout over ::lh_ui_widget_t.
 */

#include <lh/ui/grid.h>

#include <lh/core/assert/runtime.h>

lh_usize_t
lh_ui_grid_get_columns(const lh_ui_grid_t *self)
{
    lh_assert_runtime_ref(self);
    return self->columns;
}

lh_void
lh_ui_grid_set_columns(lh_ui_grid_t *self, lh_usize_t columns)
{
    lh_assert_runtime_ref(self);
    self->columns = (columns > 0U) ? columns : 1U;
}

lh_math_scalar_t
lh_ui_grid_get_padding(const lh_ui_grid_t *self)
{
    lh_assert_runtime_ref(self);
    return self->padding;
}

lh_void
lh_ui_grid_set_padding(lh_ui_grid_t *self, lh_math_scalar_t padding)
{
    lh_assert_runtime_ref(self);
    self->padding = lh_math_max(0, padding);
}

lh_math_scalar_t
lh_ui_grid_get_gap_x(const lh_ui_grid_t *self)
{
    lh_assert_runtime_ref(self);
    return self->gap_x;
}

lh_void
lh_ui_grid_set_gap_x(lh_ui_grid_t *self, lh_math_scalar_t gap_x)
{
    lh_assert_runtime_ref(self);
    self->gap_x = lh_math_max(0, gap_x);
}

lh_math_scalar_t
lh_ui_grid_get_gap_y(const lh_ui_grid_t *self)
{
    lh_assert_runtime_ref(self);
    return self->gap_y;
}

lh_void
lh_ui_grid_set_gap_y(lh_ui_grid_t *self, lh_math_scalar_t gap_y)
{
    lh_assert_runtime_ref(self);
    self->gap_y = lh_math_max(0, gap_y);
}

lh_math_scalar_t
lh_ui_grid_get_row_height(const lh_ui_grid_t *self)
{
    lh_assert_runtime_ref(self);
    return self->row_height;
}

lh_void
lh_ui_grid_set_row_height(lh_ui_grid_t *self, lh_math_scalar_t row_height)
{
    lh_assert_runtime_ref(self);
    self->row_height = lh_math_max(0, row_height);
}

lh_void
lh_ui_grid_init(lh_ui_grid_t *self, lh_usize_t columns, lh_math_scalar_t padding,
                lh_math_scalar_t gap_x, lh_math_scalar_t gap_y, lh_math_scalar_t row_height)
{
    lh_ui_grid_set_columns(self, columns);
    lh_ui_grid_set_padding(self, padding);
    lh_ui_grid_set_gap_x(self, gap_x);
    lh_ui_grid_set_gap_y(self, gap_y);
    lh_ui_grid_set_row_height(self, row_height);
}

lh_void
lh_ui_grid_measure(const lh_ui_grid_t *self, const lh_ui_widget_t *widgets, lh_usize_t count,
                   const lh_math_size_t *available, lh_math_size_t *out_desired)
{
    lh_assert_runtime_ref(available);
    lh_assert_runtime_ref(out_desired);

    const lh_math_scalar_t pad = lh_ui_grid_get_padding(self);
    const lh_math_scalar_t gap_x = lh_ui_grid_get_gap_x(self);
    const lh_math_scalar_t gap_y = lh_ui_grid_get_gap_y(self);
    const lh_usize_t cols = lh_ui_grid_get_columns(self);
    const lh_math_scalar_t fixed_h = lh_ui_grid_get_row_height(self);

    const lh_math_scalar_t avail_w = lh_math_size_get_width(available);
    const lh_math_scalar_t inner_w = lh_math_max(0, avail_w - pad * 2);
    const lh_math_scalar_t total_gaps_x = gap_x * lh_cast_static(lh_math_scalar_t, cols - 1U);
    const lh_math_scalar_t cell_w =
        lh_math_max(0, inner_w - total_gaps_x) / lh_cast_static(lh_math_scalar_t, cols);

    lh_math_size_t cell_avail;
    lh_math_size_init(lh_addr_of(cell_avail), cell_w,
                      lh_math_max(0, lh_math_size_get_height(available) - pad * 2));

    lh_math_scalar_t total_h = pad * 2;
    lh_math_scalar_t max_row_w = 0;
    const lh_usize_t rows = (count + cols - 1U) / cols;

    for (lh_usize_t r = 0U; r < rows; ++r)
    {
        lh_math_scalar_t row_h = fixed_h;
        lh_math_scalar_t row_w = 0;
        const lh_usize_t start = r * cols;
        const lh_usize_t end = lh_math_min(count, start + cols);

        for (lh_usize_t i = start; i < end; ++i)
        {
            lh_math_size_t d;
            lh_ui_widget_measure(widgets + i, lh_addr_of(cell_avail), lh_addr_of(d));
            if (fixed_h <= 0)
            {
                row_h = lh_math_max(row_h, lh_math_size_get_height(lh_addr_of(d)));
            }
            if (i > start)
            {
                row_w += gap_x;
            }
            row_w += lh_math_max(cell_w, lh_math_size_get_width(lh_addr_of(d)));
        }

        max_row_w = lh_math_max(max_row_w, row_w);
        if (r > 0U)
        {
            total_h += gap_y;
        }
        total_h += row_h;
    }

    lh_math_size_init(out_desired, lh_math_max(avail_w, max_row_w + pad * 2), total_h);
}

lh_void
lh_ui_grid_arrange(const lh_ui_grid_t *self, lh_ui_widget_t *widgets, lh_usize_t count,
                   const lh_math_rect_t *bounds)
{
    lh_assert_runtime_ref(bounds);
    if (count == 0U || lh_ptr_is_null(widgets))
    {
        return;
    }

    const lh_math_scalar_t pad = lh_ui_grid_get_padding(self);
    const lh_math_scalar_t gap_x = lh_ui_grid_get_gap_x(self);
    const lh_math_scalar_t gap_y = lh_ui_grid_get_gap_y(self);
    const lh_usize_t cols = lh_ui_grid_get_columns(self);
    const lh_math_scalar_t fixed_h = lh_ui_grid_get_row_height(self);

    const lh_math_scalar_t x0 = lh_math_rect_get_x(bounds) + pad;
    const lh_math_scalar_t inner_w = lh_math_max(0, lh_math_rect_get_width(bounds) - pad * 2);
    const lh_math_scalar_t inner_h = lh_math_max(0, lh_math_rect_get_height(bounds) - pad * 2);
    const lh_math_scalar_t total_gaps_x = gap_x * lh_cast_static(lh_math_scalar_t, cols - 1U);
    const lh_math_scalar_t base_col_w =
        lh_math_max(0, inner_w - total_gaps_x) / lh_cast_static(lh_math_scalar_t, cols);

    lh_math_size_t cell_avail;
    lh_math_size_init(lh_addr_of(cell_avail), base_col_w, inner_h);

    lh_math_scalar_t cur_y = lh_math_rect_get_y(bounds) + pad;
    const lh_usize_t rows = (count + cols - 1U) / cols;

    for (lh_usize_t r = 0U; r < rows; ++r)
    {
        const lh_usize_t start = r * cols;
        const lh_usize_t end = lh_math_min(count, start + cols);

        lh_math_scalar_t row_h = fixed_h;
        if (fixed_h <= 0)
        {
            for (lh_usize_t i = start; i < end; ++i)
            {
                lh_math_size_t d;
                lh_ui_widget_measure(widgets + i, lh_addr_of(cell_avail), lh_addr_of(d));
                row_h = lh_math_max(row_h, lh_math_size_get_height(lh_addr_of(d)));
            }
        }

        lh_math_scalar_t cur_x = x0;
        for (lh_usize_t i = start; i < end; ++i)
        {
            const lh_usize_t col = i - start;
            const lh_math_scalar_t col_w =
                (col + 1U == cols) ? lh_math_max(0, (x0 + inner_w) - cur_x) : base_col_w;
            lh_math_rect_t cell;
            lh_math_rect_init(lh_addr_of(cell), cur_x, cur_y, col_w, row_h);
            lh_ui_widget_arrange(widgets + i, lh_addr_of(cell));
            cur_x += col_w + gap_x;
        }

        cur_y += row_h + gap_y;
    }
}
