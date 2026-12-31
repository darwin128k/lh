/**
 * @file wrap.c
 * @brief Non-owning wrapping flow layout over ::lh_ui_widget_t.
 */

#include <lh/ui/wrap.h>

#include <lh/core/assert/runtime.h>

lh_math_scalar_t
lh_ui_wrap_get_padding(const lh_ui_wrap_t *self)
{
    lh_assert_runtime_ref(self);
    return self->padding;
}

lh_void
lh_ui_wrap_set_padding(lh_ui_wrap_t *self, lh_math_scalar_t padding)
{
    lh_assert_runtime_ref(self);
    self->padding = lh_math_max(0, padding);
}

lh_math_scalar_t
lh_ui_wrap_get_gap_x(const lh_ui_wrap_t *self)
{
    lh_assert_runtime_ref(self);
    return self->gap_x;
}

lh_void
lh_ui_wrap_set_gap_x(lh_ui_wrap_t *self, lh_math_scalar_t gap_x)
{
    lh_assert_runtime_ref(self);
    self->gap_x = lh_math_max(0, gap_x);
}

lh_math_scalar_t
lh_ui_wrap_get_gap_y(const lh_ui_wrap_t *self)
{
    lh_assert_runtime_ref(self);
    return self->gap_y;
}

lh_void
lh_ui_wrap_set_gap_y(lh_ui_wrap_t *self, lh_math_scalar_t gap_y)
{
    lh_assert_runtime_ref(self);
    self->gap_y = lh_math_max(0, gap_y);
}

lh_void
lh_ui_wrap_init(lh_ui_wrap_t *self, lh_math_scalar_t padding, lh_math_scalar_t gap_x,
                lh_math_scalar_t gap_y)
{
    lh_ui_wrap_set_padding(self, padding);
    lh_ui_wrap_set_gap_x(self, gap_x);
    lh_ui_wrap_set_gap_y(self, gap_y);
}

lh_void
lh_ui_wrap_measure(const lh_ui_wrap_t *self, const lh_ui_widget_t *widgets, lh_usize_t count,
                   const lh_math_size_t *available, lh_math_size_t *out_desired)
{
    lh_assert_runtime_ref(available);
    lh_assert_runtime_ref(out_desired);

    const lh_math_scalar_t pad = lh_ui_wrap_get_padding(self);
    const lh_math_scalar_t gap_x = lh_ui_wrap_get_gap_x(self);
    const lh_math_scalar_t gap_y = lh_ui_wrap_get_gap_y(self);
    const lh_math_scalar_t inner_w = lh_math_max(0, lh_math_size_get_width(available) - pad * 2);
    const lh_math_scalar_t inner_h = lh_math_max(0, lh_math_size_get_height(available) - pad * 2);

    lh_math_size_t item_avail;
    lh_math_size_init(lh_addr_of(item_avail), inner_w, inner_h);

    lh_math_scalar_t cur_x = 0;
    lh_math_scalar_t cur_y = 0;
    lh_math_scalar_t row_h = 0;
    lh_math_scalar_t max_w = 0;
    lh_bool_t row_has_item = lh_bool_false;

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_math_size_t d;
        lh_ui_widget_measure(widgets + i, lh_addr_of(item_avail), lh_addr_of(d));
        const lh_math_scalar_t iw = lh_math_size_get_width(lh_addr_of(d));
        const lh_math_scalar_t ih = lh_math_size_get_height(lh_addr_of(d));

        const lh_math_scalar_t next_x = row_has_item ? (cur_x + gap_x) : cur_x;
        if (row_has_item && next_x + iw > inner_w)
        {
            max_w = lh_math_max(max_w, cur_x);
            cur_y += row_h + gap_y;
            cur_x = iw;
            row_h = ih;
        }
        else
        {
            cur_x = next_x + iw;
            row_h = lh_math_max(row_h, ih);
            row_has_item = lh_bool_true;
        }
    }

    max_w = lh_math_max(max_w, cur_x);
    const lh_math_scalar_t total_h = row_has_item ? (cur_y + row_h + pad * 2) : (pad * 2);
    lh_math_size_init(out_desired, max_w + pad * 2, total_h);
}

lh_void
lh_ui_wrap_arrange(const lh_ui_wrap_t *self, lh_ui_widget_t *widgets, lh_usize_t count,
                   const lh_math_rect_t *bounds)
{
    lh_assert_runtime_ref(bounds);
    if (count == 0U || lh_ptr_is_null(widgets))
    {
        return;
    }

    const lh_math_scalar_t pad = lh_ui_wrap_get_padding(self);
    const lh_math_scalar_t gap_x = lh_ui_wrap_get_gap_x(self);
    const lh_math_scalar_t gap_y = lh_ui_wrap_get_gap_y(self);
    const lh_math_scalar_t x0 = lh_math_rect_get_x(bounds) + pad;
    const lh_math_scalar_t inner_w = lh_math_max(0, lh_math_rect_get_width(bounds) - pad * 2);
    const lh_math_scalar_t inner_h = lh_math_max(0, lh_math_rect_get_height(bounds) - pad * 2);

    lh_math_size_t item_avail;
    lh_math_size_init(lh_addr_of(item_avail), inner_w, inner_h);

    lh_math_scalar_t cur_x = x0;
    lh_math_scalar_t cur_y = lh_math_rect_get_y(bounds) + pad;
    lh_math_scalar_t row_h = 0;
    lh_bool_t row_has_item = lh_bool_false;

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_math_size_t d;
        lh_ui_widget_measure(widgets + i, lh_addr_of(item_avail), lh_addr_of(d));
        const lh_math_scalar_t iw = lh_math_size_get_width(lh_addr_of(d));
        const lh_math_scalar_t ih = lh_math_size_get_height(lh_addr_of(d));

        const lh_math_scalar_t place_x = row_has_item ? (cur_x + gap_x) : cur_x;
        if (row_has_item && (place_x - x0) + iw > inner_w)
        {
            cur_y += row_h + gap_y;
            cur_x = x0;
            row_h = ih;
        }
        else
        {
            cur_x = place_x;
            row_h = lh_math_max(row_h, ih);
            row_has_item = lh_bool_true;
        }

        lh_math_rect_t cell;
        lh_math_rect_init(lh_addr_of(cell), cur_x, cur_y, iw, ih);
        lh_ui_widget_arrange(widgets + i, lh_addr_of(cell));
        cur_x += iw;
    }
}
