/**
 * @file layout.c
 * @brief Non-owning stack layout over ::lh_ui_widget_t.
 */

#include <lh/ui/layout.h>

#include <lh/core/assert/runtime.h>

lh_ui_layout_axis_t
lh_ui_layout_get_axis(const lh_ui_layout_t *self)
{
    lh_assert_runtime_ref(self);
    return self->axis;
}

lh_void
lh_ui_layout_set_axis(lh_ui_layout_t *self, lh_ui_layout_axis_t axis)
{
    lh_assert_runtime_ref(self);
    self->axis = axis;
}

lh_math_scalar_t
lh_ui_layout_get_padding(const lh_ui_layout_t *self)
{
    lh_assert_runtime_ref(self);
    return self->padding;
}

lh_void
lh_ui_layout_set_padding(lh_ui_layout_t *self, lh_math_scalar_t padding)
{
    lh_assert_runtime_ref(self);
    self->padding = padding;
}

lh_math_scalar_t
lh_ui_layout_get_gap(const lh_ui_layout_t *self)
{
    lh_assert_runtime_ref(self);
    return self->gap;
}

lh_void
lh_ui_layout_set_gap(lh_ui_layout_t *self, lh_math_scalar_t gap)
{
    lh_assert_runtime_ref(self);
    self->gap = gap;
}

lh_bool_t
lh_ui_layout_is_stretch(const lh_ui_layout_t *self)
{
    lh_assert_runtime_ref(self);
    return self->stretch;
}

lh_void
lh_ui_layout_set_stretch(lh_ui_layout_t *self, lh_bool_t stretch)
{
    lh_assert_runtime_ref(self);
    self->stretch = stretch;
}

lh_void
lh_ui_layout_init(lh_ui_layout_t *self, lh_ui_layout_axis_t axis, lh_math_scalar_t padding,
                  lh_math_scalar_t gap, lh_bool_t stretch)
{
    lh_ui_layout_set_axis(self, axis);
    lh_ui_layout_set_padding(self, padding);
    lh_ui_layout_set_gap(self, gap);
    lh_ui_layout_set_stretch(self, stretch);
}

lh_void
lh_ui_layout_measure(const lh_ui_layout_t *self, const lh_ui_widget_t *widgets, lh_usize_t count,
                     const lh_math_size_t *available, lh_math_size_t *out_desired)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(available);
    lh_assert_runtime_ref(out_desired);

    const lh_math_scalar_t padding = lh_ui_layout_get_padding(self);
    const lh_math_scalar_t gap = lh_ui_layout_get_gap(self);
    const lh_bool_t vertical = lh_math_eq(lh_ui_layout_get_axis(self), lh_ui_layout_axis_vertical);

    lh_math_scalar_t inner_w = lh_math_size_get_width(available) - 2 * padding;
    lh_math_scalar_t inner_h = lh_math_size_get_height(available) - 2 * padding;
    if (lh_math_lt(inner_w, 0))
    {
        inner_w = 0;
    }
    if (lh_math_lt(inner_h, 0))
    {
        inner_h = 0;
    }
    lh_math_size_t child_avail;
    lh_math_size_init(lh_addr_of(child_avail), inner_w, inner_h);

    lh_math_scalar_t total_w = 0;
    lh_math_scalar_t total_h = 0;
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_math_size_t child_size;
        lh_ui_widget_measure(widgets + i, lh_addr_of(child_avail), lh_addr_of(child_size));
        const lh_math_scalar_t cw = lh_math_size_get_width(lh_addr_of(child_size));
        const lh_math_scalar_t ch = lh_math_size_get_height(lh_addr_of(child_size));
        if (vertical)
        {
            total_w = lh_math_max(total_w, cw);
            total_h += ch;
            if (lh_math_gt(i, 0U))
            {
                total_h += gap;
            }
        }
        else
        {
            total_h = lh_math_max(total_h, ch);
            total_w += cw;
            if (lh_math_gt(i, 0U))
            {
                total_w += gap;
            }
        }
    }

    lh_math_size_init(out_desired, total_w + 2 * padding, total_h + 2 * padding);
}

lh_void
lh_ui_layout_arrange(const lh_ui_layout_t *self, lh_ui_widget_t *widgets, lh_usize_t count,
                     const lh_math_rect_t *bounds)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(bounds);
    if (lh_math_eq(count, 0U))
    {
        return;
    }
    lh_assert_runtime_ref(widgets);

    const lh_math_scalar_t padding = lh_ui_layout_get_padding(self);
    const lh_math_scalar_t gap = lh_ui_layout_get_gap(self);
    const lh_bool_t vertical = lh_math_eq(lh_ui_layout_get_axis(self), lh_ui_layout_axis_vertical);
    const lh_bool_t stretch = lh_ui_layout_is_stretch(self);

    lh_math_scalar_t inner_w = lh_math_rect_get_width(bounds) - 2 * padding;
    lh_math_scalar_t inner_h = lh_math_rect_get_height(bounds) - 2 * padding;
    if (lh_math_lt(inner_w, 0))
    {
        inner_w = 0;
    }
    if (lh_math_lt(inner_h, 0))
    {
        inner_h = 0;
    }

    lh_math_size_t child_avail;
    lh_math_size_init(lh_addr_of(child_avail), inner_w, inner_h);

    lh_u32_t total_flex = 0U;
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        total_flex += lh_ui_widget_get_flex(widgets + i);
    }

    lh_math_scalar_t rem_primary = 0;
    if (total_flex > 0U)
    {
        const lh_math_scalar_t inner_primary = vertical ? inner_h : inner_w;
        const lh_math_scalar_t total_gap =
            (count > 1U) ? lh_cast_static(lh_math_scalar_t, count - 1U) * gap : 0;
        lh_math_scalar_t fixed_primary = 0;
        for (lh_usize_t i = 0U; i < count; ++i)
        {
            if (lh_ui_widget_get_flex(widgets + i) == 0U)
            {
                lh_math_size_t desired;
                lh_ui_widget_measure(widgets + i, lh_addr_of(child_avail), lh_addr_of(desired));
                fixed_primary += vertical ? lh_math_size_get_height(lh_addr_of(desired))
                                          : lh_math_size_get_width(lh_addr_of(desired));
            }
        }
        rem_primary = inner_primary - fixed_primary - total_gap;
        if (lh_math_lt(rem_primary, 0))
        {
            rem_primary = 0;
        }
    }

    lh_u32_t rem_flex = total_flex;
    lh_math_scalar_t rem_left = rem_primary;
    lh_math_scalar_t cursor_x = lh_math_rect_get_x(bounds) + padding;
    lh_math_scalar_t cursor_y = lh_math_rect_get_y(bounds) + padding;
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        const lh_u16_t flex = lh_ui_widget_get_flex(widgets + i);
        lh_math_scalar_t w = 0;
        lh_math_scalar_t h = 0;
        if (flex > 0U && total_flex > 0U)
        {
            lh_math_scalar_t share =
                (flex >= rem_flex)
                    ? rem_left
                    : lh_cast_static(lh_math_scalar_t,
                                     (lh_cast_static(lh_s64_t, rem_left) * flex) / rem_flex);
            rem_left -= share;
            rem_flex -= flex;
            if (vertical)
            {
                w = stretch ? inner_w : lh_math_rect_get_width(lh_ui_widget_get_rect(widgets + i));
                h = share;
            }
            else
            {
                w = share;
                h = stretch ? inner_h : lh_math_rect_get_height(lh_ui_widget_get_rect(widgets + i));
            }
        }
        else
        {
            lh_math_size_t desired;
            lh_ui_widget_measure(widgets + i, lh_addr_of(child_avail), lh_addr_of(desired));
            w = lh_math_size_get_width(lh_addr_of(desired));
            h = lh_math_size_get_height(lh_addr_of(desired));
            if (vertical && stretch)
            {
                w = inner_w;
            }
            else if (!vertical && stretch)
            {
                h = inner_h;
            }
        }

        lh_math_rect_t child_rect;
        lh_math_rect_init(lh_addr_of(child_rect), cursor_x, cursor_y, w, h);
        lh_ui_widget_arrange(widgets + i, lh_addr_of(child_rect));

        if (vertical)
        {
            cursor_y += h + gap;
        }
        else
        {
            cursor_x += w + gap;
        }
    }
}
