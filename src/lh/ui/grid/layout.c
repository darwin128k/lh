/** @file layout.c @brief Row-major grid layout with explicit tracks and spans. */

#include <lh/ui/grid/layout.h>

#include <lh/core/math.h>
#include <lh/core/util/addr.h>
#include <lh/ui/box.h>

lh_ui_object_t *
lh_ui_grid_layout_get_object_mut(lh_ui_grid_layout_t *self)
{
    return &self->object;
}

lh_u8_t
lh_ui_grid_layout_get_column_count(const lh_ui_grid_layout_t *self)
{
    return self->column_count;
}

void
lh_ui_grid_layout_set_column_count(lh_ui_grid_layout_t *self, lh_u8_t column_count)
{
    self->column_count = column_count;
}

const lh_u16_t *
lh_ui_grid_layout_get_column_widths(const lh_ui_grid_layout_t *self)
{
    return self->column_widths;
}

void
lh_ui_grid_layout_set_column_widths(lh_ui_grid_layout_t *self, const lh_u16_t *column_widths)
{
    self->column_widths = column_widths;
}

lh_u8_t
lh_ui_grid_layout_get_column_width_count(const lh_ui_grid_layout_t *self)
{
    return self->column_width_count;
}

void
lh_ui_grid_layout_set_column_width_count(lh_ui_grid_layout_t *self, lh_u8_t column_width_count)
{
    self->column_width_count = column_width_count;
}

const lh_u8_t *
lh_ui_grid_layout_get_column_spans(const lh_ui_grid_layout_t *self)
{
    return self->column_spans;
}

void
lh_ui_grid_layout_set_column_spans(lh_ui_grid_layout_t *self, const lh_u8_t *column_spans)
{
    self->column_spans = column_spans;
}

lh_u8_t
lh_ui_grid_layout_get_column_span_count(const lh_ui_grid_layout_t *self)
{
    return self->column_span_count;
}

void
lh_ui_grid_layout_set_column_span_count(lh_ui_grid_layout_t *self, lh_u8_t column_span_count)
{
    self->column_span_count = column_span_count;
}

const lh_u16_t *
lh_ui_grid_layout_get_row_heights(const lh_ui_grid_layout_t *self)
{
    return self->row_heights;
}

void
lh_ui_grid_layout_set_row_heights(lh_ui_grid_layout_t *self, const lh_u16_t *row_heights)
{
    self->row_heights = row_heights;
}

lh_u8_t
lh_ui_grid_layout_get_row_height_count(const lh_ui_grid_layout_t *self)
{
    return self->row_height_count;
}

void
lh_ui_grid_layout_set_row_height_count(lh_ui_grid_layout_t *self, lh_u8_t row_height_count)
{
    self->row_height_count = row_height_count;
}

lh_ui_layout_alignment_t
lh_ui_grid_layout_get_horizontal_alignment(const lh_ui_grid_layout_t *self)
{
    return self->horizontal_alignment;
}

void
lh_ui_grid_layout_set_horizontal_alignment(lh_ui_grid_layout_t *self,
                                           lh_ui_layout_alignment_t horizontal_alignment)
{
    self->horizontal_alignment = horizontal_alignment;
}

lh_ui_layout_alignment_t
lh_ui_grid_layout_get_vertical_alignment(const lh_ui_grid_layout_t *self)
{
    return self->vertical_alignment;
}

void
lh_ui_grid_layout_set_vertical_alignment(lh_ui_grid_layout_t *self,
                                         lh_ui_layout_alignment_t vertical_alignment)
{
    self->vertical_alignment = vertical_alignment;
}

lh_u16_t
lh_ui_grid_layout_get_column_gap(const lh_ui_grid_layout_t *self)
{
    return self->column_gap;
}

void
lh_ui_grid_layout_set_column_gap(lh_ui_grid_layout_t *self, lh_u16_t column_gap)
{
    self->column_gap = column_gap;
}

lh_u16_t
lh_ui_grid_layout_get_row_gap(const lh_ui_grid_layout_t *self)
{
    return self->row_gap;
}

void
lh_ui_grid_layout_set_row_gap(lh_ui_grid_layout_t *self, lh_u16_t row_gap)
{
    self->row_gap = row_gap;
}

lh_u8_t
lh_ui_grid_layout_get_columns(const lh_ui_grid_layout_t *self)
{
    lh_u8_t columns = lh_ui_grid_layout_get_column_count(self);
    return columns == 0 ? 1 : columns;
}

lh_u32_t
lh_ui_grid_layout_get_row_height(const lh_ui_grid_layout_t *self, lh_u32_t row,
                                 lh_u32_t default_height)
{
    return lh_ui_grid_layout_get_row_heights(self) != lh_null &&
                   row < lh_ui_grid_layout_get_row_height_count(self)
               ? lh_ui_grid_layout_get_row_heights(self)[row]
               : default_height;
}

static const lh_ui_object_class_t lh_ui_grid_layout_class = {lh_ui_box_paint_object,
                                                             lh_ui_grid_layout_arrange,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null,
                                                             lh_null};

void
lh_ui_grid_layout_init(lh_ui_grid_layout_t *self, const lh_math_rect_t *bounds, lh_u8_t columns)
{
    lh_ui_object_init(lh_ui_grid_layout_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_grid_layout_get_object_mut(self), &lh_ui_grid_layout_class);
    lh_ui_grid_layout_set_column_count(self, columns == 0 ? 1 : columns);
    lh_ui_grid_layout_set_column_widths(self, lh_null);
    lh_ui_grid_layout_set_column_width_count(self, 0);
    lh_ui_grid_layout_set_column_spans(self, lh_null);
    lh_ui_grid_layout_set_column_span_count(self, 0);
    lh_ui_grid_layout_set_row_heights(self, lh_null);
    lh_ui_grid_layout_set_row_height_count(self, 0);
    lh_ui_grid_layout_set_horizontal_alignment(self, LH_UI_LAYOUT_ALIGN_START);
    lh_ui_grid_layout_set_vertical_alignment(self, LH_UI_LAYOUT_ALIGN_START);
    lh_ui_grid_layout_set_column_gap(self, 0);
    lh_ui_grid_layout_set_row_gap(self, 0);
}

void
lh_ui_grid_layout_set_columns(lh_ui_grid_layout_t *self, lh_u8_t columns)
{
    if (columns == 0 || columns == lh_ui_grid_layout_get_column_count(self))
    {
        return;
    }
    lh_ui_grid_layout_set_column_count(self, columns);
    lh_ui_grid_layout_set_column_widths(self, lh_null);
    lh_ui_grid_layout_set_column_width_count(self, 0);
    lh_ui_grid_layout_set_column_spans(self, lh_null);
    lh_ui_grid_layout_set_column_span_count(self, 0);
    lh_ui_grid_layout_set_row_heights(self, lh_null);
    lh_ui_grid_layout_set_row_height_count(self, 0);
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object_mut(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object_mut(self));
}

lh_bool_t
lh_ui_grid_layout_try_set_column_widths(lh_ui_grid_layout_t *self, const lh_u16_t *widths,
                                        lh_u8_t count)
{
    if ((widths == lh_null && count != 0) ||
        (widths != lh_null && count != lh_ui_grid_layout_get_column_count(self)))
    {
        return lh_bool_false;
    }
    if (lh_ui_grid_layout_get_column_widths(self) == widths &&
        lh_ui_grid_layout_get_column_width_count(self) == count)
    {
        return lh_bool_true;
    }
    lh_ui_grid_layout_set_column_widths(self, widths);
    lh_ui_grid_layout_set_column_width_count(self, count);
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object_mut(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object_mut(self));
    return lh_bool_true;
}

lh_bool_t
lh_ui_grid_layout_try_set_column_spans(lh_ui_grid_layout_t *self, const lh_u8_t *spans,
                                       lh_u8_t count)
{
    if ((spans == lh_null && count != 0) || (spans != lh_null && count == 0))
    {
        return lh_bool_false;
    }
    for (lh_u8_t index = 0; index < count; ++index)
    {
        if (spans[index] > lh_ui_grid_layout_get_column_count(self))
        {
            return lh_bool_false;
        }
    }
    if (lh_ui_grid_layout_get_column_spans(self) == spans &&
        lh_ui_grid_layout_get_column_span_count(self) == count)
    {
        return lh_bool_true;
    }
    lh_ui_grid_layout_set_column_spans(self, spans);
    lh_ui_grid_layout_set_column_span_count(self, count);
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object_mut(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object_mut(self));
    return lh_bool_true;
}

lh_bool_t
lh_ui_grid_layout_try_set_row_heights(lh_ui_grid_layout_t *self, const lh_u16_t *heights,
                                      lh_u8_t count)
{
    if ((heights == lh_null && count != 0) || (heights != lh_null && count == 0))
    {
        return lh_bool_false;
    }
    if (lh_ui_grid_layout_get_row_heights(self) == heights &&
        lh_ui_grid_layout_get_row_height_count(self) == count)
    {
        return lh_bool_true;
    }
    lh_ui_grid_layout_set_row_heights(self, heights);
    lh_ui_grid_layout_set_row_height_count(self, count);
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object_mut(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object_mut(self));
    return lh_bool_true;
}

void
lh_ui_grid_layout_set_gap(lh_ui_grid_layout_t *self, lh_u16_t column_gap, lh_u16_t row_gap)
{
    if (lh_ui_grid_layout_get_column_gap(self) == column_gap &&
        lh_ui_grid_layout_get_row_gap(self) == row_gap)
    {
        return;
    }
    lh_ui_grid_layout_set_column_gap(self, column_gap);
    lh_ui_grid_layout_set_row_gap(self, row_gap);
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object_mut(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object_mut(self));
}

void
lh_ui_grid_layout_set_alignment(lh_ui_grid_layout_t *self, lh_ui_layout_alignment_t horizontal,
                                lh_ui_layout_alignment_t vertical)
{
    if (horizontal < LH_UI_LAYOUT_ALIGN_START || horizontal > LH_UI_LAYOUT_ALIGN_STRETCH ||
        vertical < LH_UI_LAYOUT_ALIGN_START || vertical > LH_UI_LAYOUT_ALIGN_STRETCH ||
        (lh_ui_grid_layout_get_horizontal_alignment(self) == horizontal &&
         lh_ui_grid_layout_get_vertical_alignment(self) == vertical))
    {
        return;
    }
    lh_ui_grid_layout_set_horizontal_alignment(self, horizontal);
    lh_ui_grid_layout_set_vertical_alignment(self, vertical);
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object_mut(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object_mut(self));
}

void
lh_ui_grid_layout_arrange(lh_ui_object_t *object)
{
    lh_ui_grid_layout_t *self = (lh_ui_grid_layout_t *)object;
    const lh_ui_object_t *child;
    const lh_math_rect_t *parent_bounds = lh_ui_object_get_bounds(object);
    lh_u32_t child_count = 0, row_height = 0, default_row_height;
    lh_u8_t columns = lh_ui_grid_layout_get_column_count(self) == 0
                          ? 1
                          : lh_ui_grid_layout_get_column_count(self);
    /* The cells lie inside the box: its border and its padding, from its style. */
    lh_u16_t inset_top;
    lh_u16_t inset_right;
    lh_u16_t inset_bottom;
    lh_u16_t inset_left;

    lh_ui_box_get_object_insets(object, &inset_top, &inset_right, &inset_bottom, &inset_left);

    lh_u32_t height;
    lh_u16_t minimum;
    lh_u16_t maximum;
    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        lh_ui_layout_constraints_get_limits(lh_ui_object_get_layout_constraints(child),
                                            lh_bool_false, &minimum, &maximum);
        height = lh_math_clamp(lh_ui_object_get_preferred_height(child), minimum, maximum);
        if (height > row_height)
        {
            row_height = height;
        }
        ++child_count;
    }
    if (child_count == 0)
    {
        return;
    }

    lh_u32_t content_width = lh_math_rect_get_width(parent_bounds);
    content_width = content_width > (lh_u32_t)inset_left + inset_right
                        ? content_width - inset_left - inset_right
                        : 0;
    lh_u32_t available_width;
    available_width =
        content_width > (lh_u32_t)(columns - 1u) * lh_ui_grid_layout_get_column_gap(self)
            ? content_width - (lh_u32_t)(columns - 1u) * lh_ui_grid_layout_get_column_gap(self)
            : 0;
    lh_u32_t base_cell_width = available_width / columns;
    lh_u32_t remainder = available_width % columns;
    lh_u32_t fixed_width = 0;
    lh_u32_t flexible_columns = 0;
    lh_u32_t column;
    if (lh_ui_grid_layout_get_column_widths(self) != lh_null &&
        lh_ui_grid_layout_get_column_width_count(self) == columns)
    {
        for (column = 0; column < columns; ++column)
        {
            if (lh_ui_grid_layout_get_column_widths(self)[column] == 0)
            {
                ++flexible_columns;
            }
            else
            {
                fixed_width += lh_ui_grid_layout_get_column_widths(self)[column];
            }
        }
    }
    lh_u32_t flexible_width = available_width > fixed_width ? available_width - fixed_width : 0;
    lh_u32_t flexible_base = flexible_columns == 0 ? 0 : flexible_width / flexible_columns;
    lh_u32_t flexible_remainder = flexible_columns == 0 ? 0 : flexible_width % flexible_columns;
    default_row_height = row_height;
    column = 0;
    lh_u32_t flexible_index = 0;
    lh_u32_t child_index = 0;
    lh_u32_t row_index = 0;
    row_height = lh_ui_grid_layout_get_row_height(self, row_index, default_row_height);
    lh_u32_t cell_x = inset_left;
    lh_u32_t cell_y = inset_top;

    lh_math_rect_t output;
    lh_u32_t span;
    lh_u32_t cell_width;
    lh_u32_t width;
    lh_u32_t x;
    lh_u32_t y;
    lh_u32_t horizontal_inset;
    lh_u32_t vertical_inset;
    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        span = child_index < lh_ui_grid_layout_get_column_span_count(self) &&
                       lh_ui_grid_layout_get_column_spans(self) != lh_null
                   ? lh_ui_grid_layout_get_column_spans(self)[child_index]
                   : 1u;
        ++child_index;
        if (span == 0)
        {
            span = 1;
        }
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        if (column + span > columns)
        {
            column = 0;
            flexible_index = 0;
            cell_x = inset_left;
            cell_y += row_height + lh_ui_grid_layout_get_row_gap(self);
            ++row_index;
            row_height = lh_ui_grid_layout_get_row_height(self, row_index, default_row_height);
        }

        cell_width = 0;
        for (lh_u32_t track = column; track < column + span; ++track)
        {
            if (lh_ui_grid_layout_get_column_widths(self) != lh_null &&
                lh_ui_grid_layout_get_column_width_count(self) == columns)
            {
                lh_u16_t track_width = lh_ui_grid_layout_get_column_widths(self)[track];
                if (track_width == 0)
                {
                    cell_width += flexible_base + (flexible_index < flexible_remainder ? 1u : 0u);
                    ++flexible_index;
                }
                else
                {
                    cell_width += track_width;
                }
            }
            else
            {
                cell_width += base_cell_width + (track < remainder ? 1u : 0u);
            }
            if (track + 1u < column + span)
            {
                cell_width += lh_ui_grid_layout_get_column_gap(self);
            }
        }
        cell_width = lh_math_min(cell_width, LH_U16_T_MAX);

        lh_ui_layout_constraints_get_limits(lh_ui_object_get_layout_constraints(child),
                                            lh_bool_true, &minimum, &maximum);
        width = lh_math_clamp(lh_ui_object_get_preferred_width(child), minimum, maximum);
        if (lh_ui_grid_layout_get_horizontal_alignment(self) == LH_UI_LAYOUT_ALIGN_STRETCH)
        {
            width = lh_math_clamp((lh_u16_t)cell_width, minimum, maximum);
        }
        lh_ui_layout_constraints_get_limits(lh_ui_object_get_layout_constraints(child),
                                            lh_bool_false, &minimum, &maximum);
        height = lh_math_clamp(lh_ui_object_get_preferred_height(child), minimum, maximum);
        if (lh_ui_grid_layout_get_vertical_alignment(self) == LH_UI_LAYOUT_ALIGN_STRETCH)
        {
            height = lh_math_clamp((lh_u16_t)row_height, minimum, maximum);
        }

        horizontal_inset =
            width <= cell_width
                ? lh_ui_grid_layout_get_horizontal_alignment(self) == LH_UI_LAYOUT_ALIGN_CENTER
                      ? (cell_width - width) / 2u
                  : lh_ui_grid_layout_get_horizontal_alignment(self) == LH_UI_LAYOUT_ALIGN_END
                      ? cell_width - width
                      : 0
                : 0;
        vertical_inset =
            height <= row_height
                ? lh_ui_grid_layout_get_vertical_alignment(self) == LH_UI_LAYOUT_ALIGN_CENTER
                      ? (row_height - height) / 2u
                  : lh_ui_grid_layout_get_vertical_alignment(self) == LH_UI_LAYOUT_ALIGN_END
                      ? row_height - height
                      : 0
                : 0;
        x = cell_x + horizontal_inset;
        y = cell_y + vertical_inset;
        x = lh_math_min(x, lh_cast_static(lh_u32_t, LH_S16_T_MAX));
        y = lh_math_min(y, lh_cast_static(lh_u32_t, LH_S16_T_MAX));
        lh_math_rect_init(&output, (lh_s16_t)x, (lh_s16_t)y, (lh_u16_t)width, (lh_u16_t)height);
        lh_ui_object_set_layout_bounds((lh_ui_object_t *)child, &output);

        column += span;
        if (column == columns)
        {
            column = 0;
            flexible_index = 0;
            cell_x = inset_left;
            cell_y += row_height + lh_ui_grid_layout_get_row_gap(self);
            ++row_index;
            row_height = lh_ui_grid_layout_get_row_height(self, row_index, default_row_height);
        }
        else
        {
            cell_x += cell_width + lh_ui_grid_layout_get_column_gap(self);
        }
    }
}

void
lh_ui_grid_layout_apply(lh_ui_grid_layout_t *self)
{
    lh_ui_grid_layout_arrange(lh_ui_grid_layout_get_object_mut(self));
}
