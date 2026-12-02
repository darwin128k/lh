/** @file layout.c @brief Row-major grid layout with explicit tracks and spans. */

#include <lh/ui/code.h>

#include <lh/ui/grid/layout.h>

lh_ui_object_t *
lh_ui_grid_layout_get_object(lh_ui_grid_layout_t *self)
{
    return &self->object;
}

#define LH_UI_GRID_LAYOUT_GET_U8(name, field)                                                      \
    lh_u8_t lh_ui_grid_layout_get_##name(const lh_ui_grid_layout_t *self)                          \
    {                                                                                              \
        return self->field;                                                                        \
    }
#define LH_UI_GRID_LAYOUT_SET_U8(name, field)                                                      \
    void lh_ui_grid_layout_set_##name(lh_ui_grid_layout_t *self, lh_u8_t value)                    \
    {                                                                                              \
        self->field = value;                                                                       \
    }
#define LH_UI_GRID_LAYOUT_GET_U16(name, field)                                                     \
    lh_u16_t lh_ui_grid_layout_get_##name(const lh_ui_grid_layout_t *self)                         \
    {                                                                                              \
        return self->field;                                                                        \
    }
#define LH_UI_GRID_LAYOUT_SET_U16(name, field)                                                     \
    void lh_ui_grid_layout_set_##name(lh_ui_grid_layout_t *self, lh_u16_t value)                   \
    {                                                                                              \
        self->field = value;                                                                       \
    }
#define LH_UI_GRID_LAYOUT_GET_POINTER(type, name, field)                                           \
    const type *lh_ui_grid_layout_get_##name(const lh_ui_grid_layout_t *self)                      \
    {                                                                                              \
        return self->field;                                                                        \
    }
#define LH_UI_GRID_LAYOUT_SET_POINTER(type, name, field)                                           \
    void lh_ui_grid_layout_set_##name(lh_ui_grid_layout_t *self, const type *value)                \
    {                                                                                              \
        self->field = value;                                                                       \
    }
#define LH_UI_GRID_LAYOUT_GET_ALIGNMENT(name, field)                                               \
    lh_ui_layout_alignment_t lh_ui_grid_layout_get_##name(const lh_ui_grid_layout_t *self)         \
    {                                                                                              \
        return self->field;                                                                        \
    }
#define LH_UI_GRID_LAYOUT_SET_ALIGNMENT(name, field)                                               \
    void lh_ui_grid_layout_set_##name(lh_ui_grid_layout_t *self, lh_ui_layout_alignment_t value)   \
    {                                                                                              \
        self->field = value;                                                                       \
    }

LH_UI_GRID_LAYOUT_GET_U8(column_count, column_count)
LH_UI_GRID_LAYOUT_SET_U8(column_count, column_count)
LH_UI_GRID_LAYOUT_GET_POINTER(lh_u16_t, column_widths, column_widths)
LH_UI_GRID_LAYOUT_SET_POINTER(lh_u16_t, column_widths, column_widths)
LH_UI_GRID_LAYOUT_GET_U8(column_width_count, column_width_count)
LH_UI_GRID_LAYOUT_SET_U8(column_width_count, column_width_count)
LH_UI_GRID_LAYOUT_GET_POINTER(lh_u8_t, column_spans, column_spans)
LH_UI_GRID_LAYOUT_SET_POINTER(lh_u8_t, column_spans, column_spans)
LH_UI_GRID_LAYOUT_GET_U8(column_span_count, column_span_count)
LH_UI_GRID_LAYOUT_SET_U8(column_span_count, column_span_count)
LH_UI_GRID_LAYOUT_GET_POINTER(lh_u16_t, row_heights, row_heights)
LH_UI_GRID_LAYOUT_SET_POINTER(lh_u16_t, row_heights, row_heights)
LH_UI_GRID_LAYOUT_GET_U8(row_height_count, row_height_count)
LH_UI_GRID_LAYOUT_SET_U8(row_height_count, row_height_count)
LH_UI_GRID_LAYOUT_GET_ALIGNMENT(horizontal_alignment, horizontal_alignment)
LH_UI_GRID_LAYOUT_SET_ALIGNMENT(horizontal_alignment, horizontal_alignment)
LH_UI_GRID_LAYOUT_GET_ALIGNMENT(vertical_alignment, vertical_alignment)
LH_UI_GRID_LAYOUT_SET_ALIGNMENT(vertical_alignment, vertical_alignment)
LH_UI_GRID_LAYOUT_GET_U16(column_gap, column_gap)
LH_UI_GRID_LAYOUT_SET_U16(column_gap, column_gap)
LH_UI_GRID_LAYOUT_GET_U16(row_gap, row_gap)
LH_UI_GRID_LAYOUT_SET_U16(row_gap, row_gap)
LH_UI_GRID_LAYOUT_GET_U16(padding_top, padding_top)
LH_UI_GRID_LAYOUT_SET_U16(padding_top, padding_top)
LH_UI_GRID_LAYOUT_GET_U16(padding_right, padding_right)
LH_UI_GRID_LAYOUT_SET_U16(padding_right, padding_right)
LH_UI_GRID_LAYOUT_GET_U16(padding_bottom, padding_bottom)
LH_UI_GRID_LAYOUT_SET_U16(padding_bottom, padding_bottom)
LH_UI_GRID_LAYOUT_GET_U16(padding_left, padding_left)
LH_UI_GRID_LAYOUT_SET_U16(padding_left, padding_left)

#undef LH_UI_GRID_LAYOUT_GET_U8
#undef LH_UI_GRID_LAYOUT_SET_U8
#undef LH_UI_GRID_LAYOUT_GET_U16
#undef LH_UI_GRID_LAYOUT_SET_U16
#undef LH_UI_GRID_LAYOUT_GET_POINTER
#undef LH_UI_GRID_LAYOUT_SET_POINTER
#undef LH_UI_GRID_LAYOUT_GET_ALIGNMENT
#undef LH_UI_GRID_LAYOUT_SET_ALIGNMENT

lh_u8_t
lh_ui_grid_layout_get_columns(const lh_ui_grid_layout_t *self)
{
    lh_u8_t columns = lh_ui_grid_layout_get_column_count(self);
    return columns == 0 ? 1 : columns;
}

#if defined(LH_UI_CODE_BANKED)
static lh_ui_object_t *lh_ui_grid_layout_arrange_target;
#endif

static lh_u16_t
lh_ui_grid_layout_clamp(lh_u16_t value, lh_u16_t minimum, lh_u16_t maximum)
{
    if (maximum < minimum)
    {
        maximum = minimum;
    }
    if (value < minimum)
    {
        return minimum;
    }
    return value > maximum ? maximum : value;
}

static void
lh_ui_grid_layout_get_limits(const lh_ui_object_t *child, lh_bool_t horizontal, lh_u16_t *minimum,
                             lh_u16_t *maximum)
{
    const lh_ui_layout_constraints_t *constraints = lh_ui_object_get_layout_constraints(child);
    *minimum = 0;
    *maximum = 65535u;
    if (constraints == lh_null)
    {
        return;
    }
    *minimum = horizontal ? lh_ui_layout_constraints_get_minimum_width(constraints)
                          : lh_ui_layout_constraints_get_minimum_height(constraints);
    *maximum = horizontal ? lh_ui_layout_constraints_get_maximum_width(constraints)
                          : lh_ui_layout_constraints_get_maximum_height(constraints);
    if (*maximum < *minimum)
    {
        *maximum = *minimum;
    }
}

static lh_u32_t
lh_ui_grid_layout_get_row_height(const lh_ui_grid_layout_t *self, lh_u32_t row,
                                 lh_u32_t default_height)
{
    return lh_ui_grid_layout_get_row_heights(self) != lh_null &&
                   row < lh_ui_grid_layout_get_row_height_count(self)
               ? lh_ui_grid_layout_get_row_heights(self)[row]
               : default_height;
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
#endif
static void
lh_ui_grid_layout_arrange_impl(lh_ui_object_t *object)
{
    lh_ui_grid_layout_t *self = (lh_ui_grid_layout_t *)object;
    const lh_ui_object_t *child;
    const lh_ui_rect_t *parent_bounds = lh_ui_object_get_bounds(object);
    lh_ui_rect_t output;
    lh_u32_t child_count = 0, row_height = 0, default_row_height;
    lh_u32_t content_width, available_width, base_cell_width, remainder;
    lh_u32_t fixed_width, flexible_columns, flexible_width, flexible_base, flexible_remainder;
    lh_u32_t column, flexible_index, child_index, span, track, row_index;
    lh_u32_t cell_x, cell_y, cell_width, width, height;
    lh_u32_t x, y, horizontal_inset, vertical_inset;
    lh_u16_t minimum, maximum;
    lh_u8_t columns = lh_ui_grid_layout_get_column_count(self) == 0
                          ? 1
                          : lh_ui_grid_layout_get_column_count(self);

    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        lh_ui_grid_layout_get_limits(child, lh_bool_false, &minimum, &maximum);
        height =
            lh_ui_grid_layout_clamp(lh_ui_object_get_preferred_height(child), minimum, maximum);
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

    content_width = lh_ui_rect_get_width(parent_bounds);
    content_width = content_width > (lh_u32_t)lh_ui_grid_layout_get_padding_left(self) +
                                        lh_ui_grid_layout_get_padding_right(self)
                        ? content_width - lh_ui_grid_layout_get_padding_left(self) -
                              lh_ui_grid_layout_get_padding_right(self)
                        : 0;
    available_width =
        content_width > (lh_u32_t)(columns - 1u) * lh_ui_grid_layout_get_column_gap(self)
            ? content_width - (lh_u32_t)(columns - 1u) * lh_ui_grid_layout_get_column_gap(self)
            : 0;
    base_cell_width = available_width / columns;
    remainder = available_width % columns;
    fixed_width = 0;
    flexible_columns = 0;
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
    flexible_width = available_width > fixed_width ? available_width - fixed_width : 0;
    flexible_base = flexible_columns == 0 ? 0 : flexible_width / flexible_columns;
    flexible_remainder = flexible_columns == 0 ? 0 : flexible_width % flexible_columns;
    default_row_height = row_height;
    column = 0;
    flexible_index = 0;
    child_index = 0;
    row_index = 0;
    row_height = lh_ui_grid_layout_get_row_height(self, row_index, default_row_height);
    cell_x = lh_ui_grid_layout_get_padding_left(self);
    cell_y = lh_ui_grid_layout_get_padding_top(self);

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
            cell_x = lh_ui_grid_layout_get_padding_left(self);
            cell_y += row_height + lh_ui_grid_layout_get_row_gap(self);
            ++row_index;
            row_height = lh_ui_grid_layout_get_row_height(self, row_index, default_row_height);
        }

        cell_width = 0;
        for (track = column; track < column + span; ++track)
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
        if (cell_width > 65535u)
        {
            cell_width = 65535u;
        }

        lh_ui_grid_layout_get_limits(child, lh_bool_true, &minimum, &maximum);
        width = lh_ui_grid_layout_clamp(lh_ui_object_get_preferred_width(child), minimum, maximum);
        if (lh_ui_grid_layout_get_horizontal_alignment(self) == LH_UI_LAYOUT_ALIGN_STRETCH)
        {
            width = lh_ui_grid_layout_clamp((lh_u16_t)cell_width, minimum, maximum);
        }
        lh_ui_grid_layout_get_limits(child, lh_bool_false, &minimum, &maximum);
        height =
            lh_ui_grid_layout_clamp(lh_ui_object_get_preferred_height(child), minimum, maximum);
        if (lh_ui_grid_layout_get_vertical_alignment(self) == LH_UI_LAYOUT_ALIGN_STRETCH)
        {
            height = lh_ui_grid_layout_clamp((lh_u16_t)row_height, minimum, maximum);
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
        if (x > 32767u)
        {
            x = 32767u;
        }
        if (y > 32767u)
        {
            y = 32767u;
        }
        lh_ui_rect_set(&output, (lh_s16_t)x, (lh_s16_t)y, (lh_u16_t)width, (lh_u16_t)height);
        lh_ui_object_set_layout_bounds((lh_ui_object_t *)child, &output);

        column += span;
        if (column == columns)
        {
            column = 0;
            flexible_index = 0;
            cell_x = lh_ui_grid_layout_get_padding_left(self);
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

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE static void
lh_ui_grid_layout_arrange_banked(void)
{
    lh_ui_grid_layout_arrange_impl(lh_ui_grid_layout_arrange_target);
}
#endif

void
lh_ui_grid_layout_arrange(lh_ui_object_t *object)
{
#if defined(LH_UI_CODE_BANKED)
    lh_ui_grid_layout_arrange_target = object;
    LH_UI_CALL_CODE_BANK(0, lh_ui_grid_layout_arrange_banked);
#else
    lh_ui_grid_layout_arrange_impl(object);
#endif
}

static const lh_ui_object_class_t lh_ui_grid_layout_class = {lh_null, lh_ui_grid_layout_arrange,
                                                             lh_null, lh_null,
                                                             lh_null, lh_null,
                                                             lh_null, lh_null,
                                                             lh_null, lh_null};

void
lh_ui_grid_layout_init(lh_ui_grid_layout_t *self, const lh_ui_rect_t *bounds, lh_u8_t columns)
{
    lh_ui_object_init(lh_ui_grid_layout_get_object(self), bounds);
    lh_ui_object_set_class(lh_ui_grid_layout_get_object(self), &lh_ui_grid_layout_class);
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
    lh_ui_grid_layout_set_padding_top(self, 0);
    lh_ui_grid_layout_set_padding_right(self, 0);
    lh_ui_grid_layout_set_padding_bottom(self, 0);
    lh_ui_grid_layout_set_padding_left(self, 0);
}

void
lh_ui_grid_layout_apply(lh_ui_grid_layout_t *self)
{
    lh_ui_grid_layout_arrange(lh_ui_grid_layout_get_object(self));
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
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object(self));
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
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object(self));
    return lh_bool_true;
}

lh_bool_t
lh_ui_grid_layout_try_set_column_spans(lh_ui_grid_layout_t *self, const lh_u8_t *spans,
                                       lh_u8_t count)
{
    lh_u8_t index;
    if ((spans == lh_null && count != 0) || (spans != lh_null && count == 0))
    {
        return lh_bool_false;
    }
    for (index = 0; index < count; ++index)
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
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object(self));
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
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object(self));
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
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object(self));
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
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object(self));
}

void
lh_ui_grid_layout_set_padding(lh_ui_grid_layout_t *self, lh_u16_t top, lh_u16_t right,
                              lh_u16_t bottom, lh_u16_t left)
{
    if (lh_ui_grid_layout_get_padding_top(self) == top &&
        lh_ui_grid_layout_get_padding_right(self) == right &&
        lh_ui_grid_layout_get_padding_bottom(self) == bottom &&
        lh_ui_grid_layout_get_padding_left(self) == left)
    {
        return;
    }
    lh_ui_grid_layout_set_padding_top(self, top);
    lh_ui_grid_layout_set_padding_right(self, right);
    lh_ui_grid_layout_set_padding_bottom(self, bottom);
    lh_ui_grid_layout_set_padding_left(self, left);
    lh_ui_object_invalidate_layout(lh_ui_grid_layout_get_object(self));
    lh_ui_object_invalidate(lh_ui_grid_layout_get_object(self));
}
