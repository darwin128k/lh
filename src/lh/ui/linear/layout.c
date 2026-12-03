/** @file layout.c @brief Fixed-size row and column container. */

#include <lh/ui/linear/layout.h>

#include <lh/core/math.h>
#include <lh/core/util/addr.h>
#include <lh/ui/box.h>

static const lh_ui_object_class_t lh_ui_linear_layout_class = {lh_ui_box_paint_object,
                                                               lh_ui_linear_layout_arrange,
                                                               lh_null,
                                                               lh_null,
                                                               lh_null,
                                                               lh_null,
                                                               lh_null,
                                                               lh_null,
                                                               lh_null,
                                                               lh_null};

lh_u32_t
lh_ui_linear_layout_get_share(lh_u32_t amount, lh_u8_t weight, lh_u32_t total_weight)
{
    if (total_weight == 0)
    {
        return 0;
    }
    return (amount / total_weight) * weight + ((amount % total_weight) * weight) / total_weight;
}

void
lh_ui_linear_layout_place_children_simple(const lh_ui_linear_layout_place_state_t *state)
{
    lh_ui_object_t *object = lh_ui_linear_layout_place_state_get_object(state);
    const lh_ui_object_t *child;
    lh_u32_t cursor = lh_ui_linear_layout_place_state_get_cursor(state);

    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        lh_u16_t width = lh_ui_object_get_preferred_width(child);
        lh_u16_t height = lh_ui_object_get_preferred_height(child);
        lh_s32_t x = lh_ui_linear_layout_place_state_get_direction(state) == LH_UI_LAYOUT_ROW
                         ? (lh_s32_t)cursor
                         : lh_ui_linear_layout_place_state_get_padding_left(state);
        lh_s32_t y = lh_ui_linear_layout_place_state_get_direction(state) == LH_UI_LAYOUT_COLUMN
                         ? (lh_s32_t)cursor
                         : lh_ui_linear_layout_place_state_get_padding_top(state);
        if (lh_ui_linear_layout_place_state_get_direction(state) == LH_UI_LAYOUT_ROW)
        {
            if (lh_ui_linear_layout_place_state_get_alignment(state) == LH_UI_LAYOUT_ALIGN_CENTER &&
                height <= lh_ui_linear_layout_place_state_get_content_height(state))
            {
                y += (lh_ui_linear_layout_place_state_get_content_height(state) - height) / 2;
            }
            else if (lh_ui_linear_layout_place_state_get_alignment(state) ==
                         LH_UI_LAYOUT_ALIGN_END &&
                     height <= lh_ui_linear_layout_place_state_get_content_height(state))
            {
                y += lh_ui_linear_layout_place_state_get_content_height(state) - height;
            }
            else if (lh_ui_linear_layout_place_state_get_alignment(state) ==
                     LH_UI_LAYOUT_ALIGN_STRETCH)
            {
                height = (lh_u16_t)lh_ui_linear_layout_place_state_get_content_height(state);
            }
        }
        else
        {
            if (lh_ui_linear_layout_place_state_get_alignment(state) == LH_UI_LAYOUT_ALIGN_CENTER &&
                width <= lh_ui_linear_layout_place_state_get_content_width(state))
            {
                x += (lh_ui_linear_layout_place_state_get_content_width(state) - width) / 2;
            }
            else if (lh_ui_linear_layout_place_state_get_alignment(state) ==
                         LH_UI_LAYOUT_ALIGN_END &&
                     width <= lh_ui_linear_layout_place_state_get_content_width(state))
            {
                x += lh_ui_linear_layout_place_state_get_content_width(state) - width;
            }
            else if (lh_ui_linear_layout_place_state_get_alignment(state) ==
                     LH_UI_LAYOUT_ALIGN_STRETCH)
            {
                width = (lh_u16_t)lh_ui_linear_layout_place_state_get_content_width(state);
            }
        }
        x = lh_math_min(x, LH_S16_T_MAX);
        y = lh_math_min(y, LH_S16_T_MAX);
        lh_math_rect_t bounds;

        lh_math_rect_init(&bounds, (lh_s16_t)x, (lh_s16_t)y, width, height);
        lh_ui_object_set_layout_bounds((lh_ui_object_t *)child, &bounds);
        const lh_u32_t step =
            (lh_u32_t)(lh_ui_linear_layout_place_state_get_direction(state) == LH_UI_LAYOUT_ROW
                           ? width
                           : height) +
            lh_ui_linear_layout_place_state_get_gap(state);
        cursor = step >= lh_cast_static(lh_u32_t, LH_S16_T_MAX) - cursor
                     ? lh_cast_static(lh_u32_t, LH_S16_T_MAX)
                     : cursor + step;
    }
}

lh_ui_object_t *
lh_ui_linear_layout_get_object_mut(lh_ui_linear_layout_t *self)
{
    return &self->object;
}

lh_ui_layout_direction_t
lh_ui_linear_layout_get_direction(const lh_ui_linear_layout_t *self)
{
    return self->direction;
}

void
lh_ui_linear_layout_set_direction(lh_ui_linear_layout_t *self, lh_ui_layout_direction_t direction)
{
    self->direction = direction;
}

lh_u16_t
lh_ui_linear_layout_get_gap(const lh_ui_linear_layout_t *self)
{
    return self->gap;
}

void
lh_ui_linear_layout_set_gap(lh_ui_linear_layout_t *self, lh_u16_t gap)
{
    self->gap = gap;
}

lh_ui_layout_alignment_t
lh_ui_linear_layout_get_alignment(const lh_ui_linear_layout_t *self)
{
    return self->alignment;
}

void
lh_ui_linear_layout_set_alignment(lh_ui_linear_layout_t *self, lh_ui_layout_alignment_t alignment)
{
    self->alignment = alignment;
}

lh_ui_layout_alignment_t
lh_ui_linear_layout_get_main_alignment(const lh_ui_linear_layout_t *self)
{
    return self->main_alignment;
}

void
lh_ui_linear_layout_set_main_alignment(lh_ui_linear_layout_t *self,
                                       lh_ui_layout_alignment_t alignment)
{
    self->main_alignment = alignment;
}

const lh_ui_object_t *
lh_ui_linear_layout_get_object(const lh_ui_linear_layout_t *self)
{
    return lh_addr_of(self->object);
}

void
lh_ui_linear_layout_prepare_allocation(const lh_ui_object_t *object, lh_bool_t horizontal,
                                       lh_bool_t growing, lh_u32_t *amount, lh_u32_t *total_weight)
{
    const lh_ui_object_t *child;
    const lh_ui_layout_constraints_t *constraints;

    *total_weight = 0;
    lh_u8_t weight;
    lh_u16_t minimum;
    lh_u16_t maximum;
    lh_u16_t basis;
    lh_u32_t capacity;
    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        lh_ui_layout_constraints_get_limits(lh_ui_object_get_layout_constraints(child), horizontal,
                                            &minimum, &maximum);
        basis = lh_math_clamp(horizontal ? lh_ui_object_get_preferred_width(child)
                                         : lh_ui_object_get_preferred_height(child),
                              minimum, maximum);
        constraints = lh_ui_object_get_layout_constraints(child);
        weight = growing                  ? lh_ui_object_get_layout_grow(child)
                 : constraints == lh_null ? 0
                                          : lh_ui_layout_constraints_get_shrink(constraints);
        capacity = growing ? (lh_u32_t)maximum - basis : (lh_u32_t)basis - minimum;
        if (weight != 0 && capacity != 0)
        {
            *total_weight += weight;
        }
    }

    lh_u16_t previous_capacity = 0;
    lh_u16_t previous_weight = 1;
    lh_bool_t found;
    lh_u32_t share;
    lh_u32_t group_capacity;
    lh_u32_t group_weight;
    lh_u16_t candidate_capacity;
    lh_u16_t candidate_weight;
    while (*amount != 0 && *total_weight != 0)
    {
        found = lh_bool_false;
        candidate_capacity = 0;
        candidate_weight = 1;
        for (child = lh_ui_object_get_first_child(object); child != lh_null;
             child = lh_ui_object_get_next_sibling(child))
        {
            if (lh_ui_object_is_collapsed(child))
            {
                continue;
            }
            lh_ui_layout_constraints_get_limits(lh_ui_object_get_layout_constraints(child),
                                                horizontal, &minimum, &maximum);
            basis = lh_math_clamp(horizontal ? lh_ui_object_get_preferred_width(child)
                                             : lh_ui_object_get_preferred_height(child),
                                  minimum, maximum);
            constraints = lh_ui_object_get_layout_constraints(child);
            weight = growing                  ? lh_ui_object_get_layout_grow(child)
                     : constraints == lh_null ? 0
                                              : lh_ui_layout_constraints_get_shrink(constraints);
            capacity = growing ? (lh_u32_t)maximum - basis : (lh_u32_t)basis - minimum;
            if (weight == 0 || capacity == 0 || capacity > LH_U16_T_MAX)
            {
                continue;
            }
            if (capacity * previous_weight <= (lh_u32_t)previous_capacity * weight)
            {
                continue;
            }
            if (!found || capacity * candidate_weight < (lh_u32_t)candidate_capacity * weight)
            {
                candidate_capacity = (lh_u16_t)capacity;
                candidate_weight = weight;
                found = lh_bool_true;
            }
        }
        if (!found)
        {
            break;
        }
        share = lh_ui_linear_layout_get_share(*amount, (lh_u8_t)candidate_weight, *total_weight);
        if (candidate_capacity > share)
        {
            break;
        }

        group_capacity = 0;
        group_weight = 0;
        for (child = lh_ui_object_get_first_child(object); child != lh_null;
             child = lh_ui_object_get_next_sibling(child))
        {
            if (lh_ui_object_is_collapsed(child))
            {
                continue;
            }
            lh_ui_layout_constraints_get_limits(lh_ui_object_get_layout_constraints(child),
                                                horizontal, &minimum, &maximum);
            basis = lh_math_clamp(horizontal ? lh_ui_object_get_preferred_width(child)
                                             : lh_ui_object_get_preferred_height(child),
                                  minimum, maximum);
            constraints = lh_ui_object_get_layout_constraints(child);
            weight = growing                  ? lh_ui_object_get_layout_grow(child)
                     : constraints == lh_null ? 0
                                              : lh_ui_layout_constraints_get_shrink(constraints);
            capacity = growing ? (lh_u32_t)maximum - basis : (lh_u32_t)basis - minimum;
            if (weight != 0 && capacity != 0 &&
                capacity * candidate_weight == (lh_u32_t)candidate_capacity * weight)
            {
                group_capacity += capacity;
                group_weight += weight;
            }
        }
        if (group_weight == 0)
        {
            break;
        }
        *amount -= group_capacity;
        *total_weight -= group_weight;
        previous_capacity = candidate_capacity;
        previous_weight = candidate_weight;
    }
}

void
lh_ui_linear_layout_place_children_complex(const lh_ui_linear_layout_place_state_t *state)
{
    lh_ui_object_t *object = lh_ui_linear_layout_place_state_get_object(state);
    const lh_ui_object_t *child;
    lh_s32_t content_width = lh_ui_linear_layout_place_state_get_content_width(state);
    lh_s32_t content_height = lh_ui_linear_layout_place_state_get_content_height(state);
    lh_u32_t cursor = lh_ui_linear_layout_place_state_get_cursor(state), step;
    lh_u32_t total_grow = lh_ui_linear_layout_place_state_get_total_grow(state),
             total_shrink = lh_ui_linear_layout_place_state_get_total_shrink(state);
    lh_u32_t remaining_free = lh_ui_linear_layout_place_state_get_remaining_free(state),
             remaining_grow = lh_ui_linear_layout_place_state_get_remaining_grow(state);
    lh_u32_t remaining_shrink = lh_ui_linear_layout_place_state_get_remaining_shrink(state);
    lh_u32_t shrink_deficit = lh_ui_linear_layout_place_state_get_shrink_deficit(state);
    lh_u32_t allocation_free = lh_ui_linear_layout_place_state_get_allocation_free(state);
    lh_u32_t allocation_grow = lh_ui_linear_layout_place_state_get_allocation_grow(state);
    lh_u32_t allocation_shrink = lh_ui_linear_layout_place_state_get_allocation_shrink(state);
    lh_u32_t allocation_shrink_weight =
        lh_ui_linear_layout_place_state_get_allocation_shrink_weight(state);
    lh_u16_t gap = lh_ui_linear_layout_place_state_get_gap(state),
             padding_top = lh_ui_linear_layout_place_state_get_padding_top(state),
             padding_left = lh_ui_linear_layout_place_state_get_padding_left(state);
    lh_ui_layout_direction_t direction = lh_ui_linear_layout_place_state_get_direction(state);
    lh_ui_layout_alignment_t alignment = lh_ui_linear_layout_place_state_get_alignment(state);
    const lh_ui_layout_constraints_t *constraints;
    lh_bool_t horizontal = lh_ui_linear_layout_place_state_is_horizontal(state);

    child = lh_ui_object_get_first_child(object);
    lh_math_rect_t output;
    lh_u8_t shrink;
    lh_bool_t frozen;
    lh_s32_t x;
    lh_s32_t y;
    lh_u32_t extra;
    lh_u32_t shrink_amount;
    lh_u16_t preferred_width;
    lh_u16_t preferred_height;
    lh_u16_t width;
    lh_u16_t height;
    lh_u16_t grow;
    lh_u16_t minimum;
    lh_u16_t maximum;
    while (child != lh_null)
    {
        if (lh_ui_object_is_collapsed(child))
        {
            child = lh_ui_object_get_next_sibling(child);
            continue;
        }
        lh_ui_layout_constraints_get_limits(lh_ui_object_get_layout_constraints(child), horizontal,
                                            &minimum, &maximum);
        preferred_width =
            lh_math_clamp(lh_ui_object_get_preferred_width(child), horizontal ? minimum : 0,
                          horizontal ? maximum : LH_U16_T_MAX);
        preferred_height =
            lh_math_clamp(lh_ui_object_get_preferred_height(child), horizontal ? 0 : minimum,
                          horizontal ? LH_U16_T_MAX : maximum);
        grow = lh_ui_object_get_layout_grow(child);
        constraints = lh_ui_object_get_layout_constraints(child);
        shrink = constraints == lh_null ? 0 : lh_ui_layout_constraints_get_shrink(constraints);
        extra = 0;
        width = preferred_width;
        height = preferred_height;
        if (grow != 0 && (horizontal ? preferred_width < maximum : preferred_height < maximum))
        {
            lh_u32_t capacity = horizontal ? (lh_u32_t)maximum - preferred_width
                                           : (lh_u32_t)maximum - preferred_height;
            lh_u32_t final_share =
                lh_ui_linear_layout_get_share(allocation_free, grow, allocation_grow);
            frozen =
                (lh_bool_t)((allocation_grow == 0 && total_grow != 0) || capacity <= final_share);
            if (frozen)
            {
                extra = capacity;
            }
            else if (remaining_grow != 0)
            {
                extra = (remaining_free * grow) / remaining_grow;
                if (extra > capacity)
                {
                    extra = capacity;
                }
            }
            if (horizontal)
            {
                width = (lh_u16_t)(width + extra);
            }
            else
            {
                height = (lh_u16_t)(height + extra);
            }
            if (!frozen)
            {
                remaining_free -= extra;
                remaining_grow -= grow;
            }
        }
        if (shrink != 0 && (horizontal ? width > minimum : height > minimum))
        {
            lh_u16_t main_size = horizontal ? width : height;
            lh_u32_t capacity = (lh_u32_t)main_size - minimum;
            lh_u32_t final_share =
                lh_ui_linear_layout_get_share(allocation_shrink, shrink, allocation_shrink_weight);
            frozen = (lh_bool_t)((allocation_shrink_weight == 0 && total_shrink != 0) ||
                                 capacity <= final_share);
            if (frozen)
            {
                shrink_amount = capacity;
            }
            else if (remaining_shrink != 0)
            {
                shrink_amount = (shrink_deficit / remaining_shrink) * shrink +
                                ((shrink_deficit % remaining_shrink) * shrink) / remaining_shrink;
            }
            else
            {
                shrink_amount = 0;
            }
            if (shrink_amount > capacity)
            {
                shrink_amount = capacity;
            }
            if (horizontal)
            {
                width = (lh_u16_t)(width - shrink_amount);
            }
            else
            {
                height = (lh_u16_t)(height - shrink_amount);
            }
            if (!frozen)
            {
                shrink_deficit -= shrink_amount;
                if (remaining_shrink >= shrink)
                {
                    remaining_shrink -= shrink;
                }
            }
        }
        x = direction == LH_UI_LAYOUT_ROW ? (lh_s32_t)cursor : padding_left;
        y = direction == LH_UI_LAYOUT_COLUMN ? (lh_s32_t)cursor : padding_top;
        if (direction == LH_UI_LAYOUT_ROW)
        {
            lh_ui_layout_constraints_get_limits(lh_ui_object_get_layout_constraints(child),
                                                lh_bool_false, &minimum, &maximum);
            height = lh_math_clamp(height, minimum, maximum);
            if (alignment == LH_UI_LAYOUT_ALIGN_BASELINE)
            {
                lh_u16_t child_baseline = lh_ui_object_get_baseline(child);
                if (child_baseline == LH_UI_OBJECT_NO_BASELINE || child_baseline > height)
                {
                    child_baseline = height;
                }
                if (lh_ui_linear_layout_place_state_get_baseline(state) >= child_baseline)
                {
                    y += lh_ui_linear_layout_place_state_get_baseline(state) - child_baseline;
                }
            }
            else if (alignment == LH_UI_LAYOUT_ALIGN_CENTER && height <= content_height)
            {
                y += (content_height - height) / 2;
            }
            else if (alignment == LH_UI_LAYOUT_ALIGN_END && height <= content_height)
            {
                y += content_height - height;
            }
            else if (alignment == LH_UI_LAYOUT_ALIGN_STRETCH)
            {
                height = lh_math_clamp((lh_u16_t)content_height, minimum, maximum);
            }
        }
        else
        {
            lh_ui_layout_constraints_get_limits(lh_ui_object_get_layout_constraints(child),
                                                lh_bool_true, &minimum, &maximum);
            width = lh_math_clamp(width, minimum, maximum);
            if (alignment == LH_UI_LAYOUT_ALIGN_CENTER && width <= content_width)
            {
                x += (content_width - width) / 2;
            }
            else if (alignment == LH_UI_LAYOUT_ALIGN_END && width <= content_width)
            {
                x += content_width - width;
            }
            else if (alignment == LH_UI_LAYOUT_ALIGN_STRETCH)
            {
                width = lh_math_clamp((lh_u16_t)content_width, minimum, maximum);
            }
        }
        x = lh_math_min(x, LH_S16_T_MAX);
        y = lh_math_min(y, LH_S16_T_MAX);
        lh_math_rect_init(&output, (lh_s16_t)x, (lh_s16_t)y, width, height);
        lh_ui_object_set_layout_bounds((lh_ui_object_t *)child, &output);

        step = (lh_u32_t)(direction == LH_UI_LAYOUT_ROW ? width : height) + gap;
        cursor = step >= lh_cast_static(lh_u32_t, LH_S16_T_MAX) - cursor
                     ? lh_cast_static(lh_u32_t, LH_S16_T_MAX)
                     : cursor + step;
        child = lh_ui_object_get_next_sibling(child);
    }
}

void
lh_ui_linear_layout_init(lh_ui_linear_layout_t *self, const lh_math_rect_t *bounds,
                         lh_ui_layout_direction_t direction, lh_u16_t gap)
{
    lh_ui_object_init(lh_ui_linear_layout_get_object_mut(self), bounds);
    lh_ui_object_set_class(lh_ui_linear_layout_get_object_mut(self), &lh_ui_linear_layout_class);
    lh_ui_linear_layout_set_direction(self, direction == LH_UI_LAYOUT_COLUMN ? LH_UI_LAYOUT_COLUMN
                                                                             : LH_UI_LAYOUT_ROW);
    lh_ui_linear_layout_set_alignment(self, LH_UI_LAYOUT_ALIGN_START);
    lh_ui_linear_layout_set_main_alignment(self, LH_UI_LAYOUT_ALIGN_START);
    lh_ui_linear_layout_set_gap(self, gap);
}

void
lh_ui_linear_layout_change_direction(lh_ui_linear_layout_t *self,
                                     lh_ui_layout_direction_t direction)
{
    if (direction == LH_UI_LAYOUT_ROW || direction == LH_UI_LAYOUT_COLUMN)
    {
        if (lh_ui_linear_layout_get_direction(self) == direction)
        {
            return;
        }
        lh_ui_linear_layout_set_direction(self, direction);
        lh_ui_object_invalidate_layout(lh_ui_linear_layout_get_object_mut(self));
        lh_ui_object_invalidate(lh_ui_linear_layout_get_object_mut(self));
    }
}

void
lh_ui_linear_layout_change_gap(lh_ui_linear_layout_t *self, lh_u16_t gap)
{
    if (lh_ui_linear_layout_get_gap(self) == gap)
    {
        return;
    }
    lh_ui_linear_layout_set_gap(self, gap);
    lh_ui_object_invalidate_layout(lh_ui_linear_layout_get_object_mut(self));
    lh_ui_object_invalidate(lh_ui_linear_layout_get_object_mut(self));
}

void
lh_ui_linear_layout_change_alignment(lh_ui_linear_layout_t *self,
                                     lh_ui_layout_alignment_t alignment)
{
    if (alignment >= LH_UI_LAYOUT_ALIGN_START && alignment <= LH_UI_LAYOUT_ALIGN_BASELINE)
    {
        if (lh_ui_linear_layout_get_alignment(self) == alignment)
        {
            return;
        }
        lh_ui_linear_layout_set_alignment(self, alignment);
        lh_ui_object_invalidate_layout(lh_ui_linear_layout_get_object_mut(self));
        lh_ui_object_invalidate(lh_ui_linear_layout_get_object_mut(self));
    }
}

void
lh_ui_linear_layout_change_main_alignment(lh_ui_linear_layout_t *self,
                                          lh_ui_layout_alignment_t alignment)
{
    if (alignment >= LH_UI_LAYOUT_ALIGN_START && alignment <= LH_UI_LAYOUT_ALIGN_END)
    {
        if (lh_ui_linear_layout_get_main_alignment(self) == alignment)
        {
            return;
        }
        lh_ui_linear_layout_set_main_alignment(self, alignment);
        lh_ui_object_invalidate_layout(lh_ui_linear_layout_get_object_mut(self));
        lh_ui_object_invalidate(lh_ui_linear_layout_get_object_mut(self));
    }
}

void
lh_ui_linear_layout_place_children(const lh_ui_linear_layout_place_state_t *state)
{
    if (lh_ui_linear_layout_place_state_is_simple(state))
    {
        lh_ui_linear_layout_place_children_simple(state);
    }
    else
    {
        lh_ui_linear_layout_place_children_complex(state);
    }
}

void
lh_ui_linear_layout_arrange(lh_ui_object_t *object)
{
    lh_ui_linear_layout_t *self = (lh_ui_linear_layout_t *)object;
    const lh_ui_object_t *child;
    const lh_math_rect_t *parent_bounds = lh_ui_object_get_bounds(object);
    const lh_ui_layout_constraints_t *constraints;

    lh_ui_layout_direction_t direction = lh_ui_linear_layout_get_direction(self);
    lh_ui_layout_alignment_t alignment = lh_ui_linear_layout_get_alignment(self);
    lh_u16_t gap = lh_ui_linear_layout_get_gap(self);
    /* The children lie inside the box: its border and its padding, from its style. */
    lh_u16_t padding_top;
    lh_u16_t padding_right;
    lh_u16_t padding_bottom;
    lh_u16_t padding_left;
    lh_ui_box_get_object_insets(object, &padding_top, &padding_right, &padding_bottom,
                                &padding_left);
    lh_bool_t horizontal = (lh_bool_t)(direction == LH_UI_LAYOUT_ROW);

    lh_u32_t cursor = direction == LH_UI_LAYOUT_ROW ? padding_left : padding_top;
    cursor = lh_math_min(cursor, lh_cast_static(lh_u32_t, LH_S16_T_MAX));
    lh_s32_t content_width =
        (lh_s32_t)lh_math_rect_get_width(parent_bounds) - padding_left - padding_right;
    lh_s32_t content_height =
        (lh_s32_t)lh_math_rect_get_height(parent_bounds) - padding_top - padding_bottom;
    if (content_width < 0)
    {
        content_width = 0;
    }
    if (content_height < 0)
    {
        content_height = 0;
    }

    lh_u32_t total_main = 0;
    lh_u32_t total_grow = 0;
    lh_u32_t total_shrink = 0;
    lh_u32_t count = 0;
    lh_u16_t target_baseline = 0;
    lh_bool_t simple = (lh_bool_t)(alignment != LH_UI_LAYOUT_ALIGN_BASELINE);
    lh_u16_t preferred_width;
    lh_u16_t preferred_height;
    lh_u16_t minimum;
    lh_u16_t maximum;
    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        lh_ui_layout_constraints_get_limits(lh_ui_object_get_layout_constraints(child), horizontal,
                                            &minimum, &maximum);
        preferred_width =
            lh_math_clamp(lh_ui_object_get_preferred_width(child), horizontal ? minimum : 0,
                          horizontal ? maximum : LH_U16_T_MAX);
        preferred_height =
            lh_math_clamp(lh_ui_object_get_preferred_height(child), horizontal ? 0 : minimum,
                          horizontal ? LH_U16_T_MAX : maximum);
        if (horizontal && alignment == LH_UI_LAYOUT_ALIGN_BASELINE)
        {
            lh_u16_t child_baseline = lh_ui_object_get_baseline(child);
            if (child_baseline == LH_UI_OBJECT_NO_BASELINE || child_baseline > preferred_height)
            {
                child_baseline = preferred_height;
            }
            if (child_baseline > target_baseline)
            {
                target_baseline = child_baseline;
            }
        }
        total_main += horizontal ? preferred_width : preferred_height;
        if ((horizontal ? preferred_width < maximum : preferred_height < maximum))
        {
            total_grow += lh_ui_object_get_layout_grow(child);
        }
        constraints = lh_ui_object_get_layout_constraints(child);
        if (constraints != lh_null || lh_ui_object_get_layout_grow(child) != 0)
        {
            simple = lh_bool_false;
        }
        if (constraints != lh_null &&
            (horizontal ? preferred_width > minimum : preferred_height > minimum))
        {
            total_shrink += lh_ui_layout_constraints_get_shrink(constraints);
        }
        ++count;
    }
    if (count > 1)
    {
        total_main += (count - 1) * gap;
    }
    lh_u32_t available_main;
    available_main =
        (lh_u32_t)(lh_ui_linear_layout_get_direction(self) == LH_UI_LAYOUT_ROW ? content_width
                                                                               : content_height);
    lh_u32_t remaining_free = available_main > total_main ? available_main - total_main : 0;
    lh_u32_t remaining_grow = total_grow;
    lh_u32_t shrink_deficit = total_main > available_main ? total_main - available_main : 0;
    lh_u32_t remaining_shrink = total_shrink;

    if (total_grow != 0)
    {
        lh_ui_linear_layout_prepare_allocation(object, horizontal, lh_bool_true, &remaining_free,
                                               &remaining_grow);
    }
    if (total_shrink != 0)
    {
        lh_ui_linear_layout_prepare_allocation(object, horizontal, lh_bool_false, &shrink_deficit,
                                               &remaining_shrink);
    }
    lh_u32_t allocation_free = remaining_free;
    lh_u32_t allocation_grow = remaining_grow;
    lh_u32_t allocation_shrink = shrink_deficit;
    lh_u32_t allocation_shrink_weight = remaining_shrink;
    lh_u32_t main_offset = 0;
    if (remaining_grow == 0)
    {
        if (lh_ui_linear_layout_get_main_alignment(self) == LH_UI_LAYOUT_ALIGN_CENTER)
        {
            main_offset = remaining_free / 2;
        }
        else if (lh_ui_linear_layout_get_main_alignment(self) == LH_UI_LAYOUT_ALIGN_END)
        {
            main_offset = remaining_free;
        }
    }
    cursor = main_offset >= lh_cast_static(lh_u32_t, LH_S16_T_MAX) - cursor
                 ? lh_cast_static(lh_u32_t, LH_S16_T_MAX)
                 : cursor + main_offset;

    lh_ui_linear_layout_place_state_t state;
    lh_ui_linear_layout_place_state_set_object(lh_addr_of(state), object);
    lh_ui_linear_layout_place_state_set_direction(lh_addr_of(state), direction);
    lh_ui_linear_layout_place_state_set_alignment(lh_addr_of(state), alignment);
    lh_ui_linear_layout_place_state_set_baseline(lh_addr_of(state), target_baseline);
    lh_ui_linear_layout_place_state_set_horizontal(lh_addr_of(state), horizontal);
    lh_ui_linear_layout_place_state_set_simple(lh_addr_of(state), simple);
    lh_ui_linear_layout_place_state_set_content_width(lh_addr_of(state), content_width);
    lh_ui_linear_layout_place_state_set_content_height(lh_addr_of(state), content_height);
    lh_ui_linear_layout_place_state_set_cursor(lh_addr_of(state), cursor);
    lh_ui_linear_layout_place_state_set_total_grow(lh_addr_of(state), total_grow);
    lh_ui_linear_layout_place_state_set_total_shrink(lh_addr_of(state), total_shrink);
    lh_ui_linear_layout_place_state_set_remaining_free(lh_addr_of(state), remaining_free);
    lh_ui_linear_layout_place_state_set_remaining_grow(lh_addr_of(state), remaining_grow);
    lh_ui_linear_layout_place_state_set_remaining_shrink(lh_addr_of(state), remaining_shrink);
    lh_ui_linear_layout_place_state_set_shrink_deficit(lh_addr_of(state), shrink_deficit);
    lh_ui_linear_layout_place_state_set_allocation_free(lh_addr_of(state), allocation_free);
    lh_ui_linear_layout_place_state_set_allocation_grow(lh_addr_of(state), allocation_grow);
    lh_ui_linear_layout_place_state_set_allocation_shrink(lh_addr_of(state), allocation_shrink);
    lh_ui_linear_layout_place_state_set_allocation_shrink_weight(lh_addr_of(state),
                                                                 allocation_shrink_weight);
    lh_ui_linear_layout_place_state_set_gap(lh_addr_of(state), gap);
    lh_ui_linear_layout_place_state_set_padding_top(lh_addr_of(state), padding_top);
    lh_ui_linear_layout_place_state_set_padding_left(lh_addr_of(state), padding_left);
    lh_ui_linear_layout_place_children(&state);
}

void
lh_ui_linear_layout_apply(lh_ui_linear_layout_t *self)
{
    lh_ui_linear_layout_arrange(lh_ui_linear_layout_get_object_mut(self));
}
