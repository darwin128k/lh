/** @file layout.c @brief Fixed-size row and column container. */

#include <lh/ui/code.h>

#include <lh/ui/linear/layout.h>
#if defined(LH_UI_CODE_BANKED)
#    include "../object/region.h"
#endif

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_NOINLINE
#endif
static lh_u16_t
lh_ui_linear_layout_clamp(lh_u16_t value, lh_u16_t minimum, lh_u16_t maximum)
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

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_NOINLINE
#endif
static void
lh_ui_linear_layout_get_bounds(const lh_ui_object_t *child, lh_bool_t horizontal, lh_u16_t *minimum,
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

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_NOINLINE
#endif
static lh_u32_t
lh_ui_linear_layout_share(lh_u32_t amount, lh_u8_t weight, lh_u32_t total_weight)
{
    if (total_weight == 0)
    {
        return 0;
    }
    return (amount / total_weight) * weight + ((amount % total_weight) * weight) / total_weight;
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_0_NOINLINE
#endif
static void
lh_ui_linear_layout_prepare_allocation(const lh_ui_object_t *object, lh_bool_t horizontal,
                                       lh_bool_t growing, lh_u32_t *amount, lh_u32_t *total_weight)
{
    const lh_ui_object_t *child;
    const lh_ui_layout_constraints_t *constraints;
    lh_u16_t minimum, maximum, basis;
    lh_u8_t weight;
    lh_u32_t capacity, share, group_capacity, group_weight;
    lh_u16_t candidate_capacity, candidate_weight, previous_capacity, previous_weight;
    lh_bool_t found;

    *total_weight = 0;
    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        lh_ui_linear_layout_get_bounds(child, horizontal, &minimum, &maximum);
        basis = lh_ui_linear_layout_clamp(horizontal ? lh_ui_object_get_preferred_width(child)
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

    previous_capacity = 0;
    previous_weight = 1;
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
            lh_ui_linear_layout_get_bounds(child, horizontal, &minimum, &maximum);
            basis = lh_ui_linear_layout_clamp(horizontal ? lh_ui_object_get_preferred_width(child)
                                                         : lh_ui_object_get_preferred_height(child),
                                              minimum, maximum);
            constraints = lh_ui_object_get_layout_constraints(child);
            weight = growing                  ? lh_ui_object_get_layout_grow(child)
                     : constraints == lh_null ? 0
                                              : lh_ui_layout_constraints_get_shrink(constraints);
            capacity = growing ? (lh_u32_t)maximum - basis : (lh_u32_t)basis - minimum;
            if (weight == 0 || capacity == 0 || capacity > 65535u)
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
        share = lh_ui_linear_layout_share(*amount, (lh_u8_t)candidate_weight, *total_weight);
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
            lh_ui_linear_layout_get_bounds(child, horizontal, &minimum, &maximum);
            basis = lh_ui_linear_layout_clamp(horizontal ? lh_ui_object_get_preferred_width(child)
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

typedef struct lh_ui_linear_layout_place_state
{
    lh_ui_object_t *object;
    lh_ui_layout_direction_t direction;
    lh_ui_layout_alignment_t alignment;
    lh_u16_t baseline;
    lh_bool_t horizontal;
    lh_bool_t simple;
    lh_s32_t content_width;
    lh_s32_t content_height;
    lh_u32_t cursor;
    lh_u32_t total_grow;
    lh_u32_t total_shrink;
    lh_u32_t remaining_free;
    lh_u32_t remaining_grow;
    lh_u32_t remaining_shrink;
    lh_u32_t shrink_deficit;
    lh_u32_t allocation_free;
    lh_u32_t allocation_grow;
    lh_u32_t allocation_shrink;
    lh_u32_t allocation_shrink_weight;
    lh_u16_t gap;
    lh_u16_t padding_top;
    lh_u16_t padding_left;
} lh_ui_linear_layout_place_state_t;

#if defined(LH_UI_CODE_BANKED)
static lh_ui_linear_layout_place_state_t lh_ui_linear_layout_banked_place_state;

static struct
{
    const lh_ui_object_t *object;
    lh_bool_t horizontal;
    lh_bool_t growing;
    lh_u32_t amount;
    lh_u32_t total_weight;
} lh_ui_linear_layout_allocation_state;

LH_UI_CODE_BANK_0_NOINLINE static void
lh_ui_linear_layout_prepare_allocation_banked(void)
{
    lh_ui_linear_layout_prepare_allocation(lh_ui_linear_layout_allocation_state.object,
                                           lh_ui_linear_layout_allocation_state.horizontal,
                                           lh_ui_linear_layout_allocation_state.growing,
                                           &lh_ui_linear_layout_allocation_state.amount,
                                           &lh_ui_linear_layout_allocation_state.total_weight);
}

static void
lh_ui_linear_layout_prepare_allocation_call(const lh_ui_object_t *object, lh_bool_t horizontal,
                                            lh_bool_t growing, lh_u32_t *amount,
                                            lh_u32_t *total_weight)
{
    lh_ui_linear_layout_allocation_state.object = object;
    lh_ui_linear_layout_allocation_state.horizontal = horizontal;
    lh_ui_linear_layout_allocation_state.growing = growing;
    lh_ui_linear_layout_allocation_state.amount = *amount;
    lh_ui_linear_layout_allocation_state.total_weight = *total_weight;
    LH_UI_CALL_CODE_BANK(0, lh_ui_linear_layout_prepare_allocation_banked);
    *amount = lh_ui_linear_layout_allocation_state.amount;
    *total_weight = lh_ui_linear_layout_allocation_state.total_weight;
}
#endif

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_2_NOINLINE
#endif
static void
lh_ui_linear_layout_place_children_complex(const lh_ui_linear_layout_place_state_t *state)
{
    lh_ui_object_t *object = state->object;
    const lh_ui_object_t *child;
    lh_ui_rect_t output;
    lh_s32_t x, y;
    lh_s32_t content_width = state->content_width;
    lh_s32_t content_height = state->content_height;
    lh_u32_t cursor = state->cursor, step;
    lh_u32_t total_grow = state->total_grow, total_shrink = state->total_shrink;
    lh_u32_t remaining_free = state->remaining_free, remaining_grow = state->remaining_grow;
    lh_u32_t remaining_shrink = state->remaining_shrink;
    lh_u32_t shrink_deficit = state->shrink_deficit;
    lh_u32_t extra, shrink_amount;
    lh_u32_t allocation_free = state->allocation_free;
    lh_u32_t allocation_grow = state->allocation_grow;
    lh_u32_t allocation_shrink = state->allocation_shrink;
    lh_u32_t allocation_shrink_weight = state->allocation_shrink_weight;
    lh_u16_t preferred_width, preferred_height, width, height, grow, minimum, maximum;
    lh_u16_t gap = state->gap, padding_top = state->padding_top, padding_left = state->padding_left;
    lh_u8_t shrink;
    lh_ui_layout_direction_t direction = state->direction;
    lh_ui_layout_alignment_t alignment = state->alignment;
    const lh_ui_layout_constraints_t *constraints;
    lh_bool_t horizontal = state->horizontal;
    lh_bool_t frozen;

    child = lh_ui_object_get_first_child(object);
    while (child != lh_null)
    {
        if (lh_ui_object_is_collapsed(child))
        {
            child = lh_ui_object_get_next_sibling(child);
            continue;
        }
        lh_ui_linear_layout_get_bounds(child, horizontal, &minimum, &maximum);
        preferred_width =
            lh_ui_linear_layout_clamp(lh_ui_object_get_preferred_width(child),
                                      horizontal ? minimum : 0, horizontal ? maximum : 65535u);
        preferred_height =
            lh_ui_linear_layout_clamp(lh_ui_object_get_preferred_height(child),
                                      horizontal ? 0 : minimum, horizontal ? 65535u : maximum);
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
                lh_ui_linear_layout_share(allocation_free, grow, allocation_grow);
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
                lh_ui_linear_layout_share(allocation_shrink, shrink, allocation_shrink_weight);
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
            lh_ui_linear_layout_get_bounds(child, lh_bool_false, &minimum, &maximum);
            height = lh_ui_linear_layout_clamp(height, minimum, maximum);
            if (alignment == LH_UI_LAYOUT_ALIGN_BASELINE)
            {
                lh_u16_t child_baseline = lh_ui_object_get_baseline(child);
                if (child_baseline == LH_UI_OBJECT_NO_BASELINE || child_baseline > height)
                {
                    child_baseline = height;
                }
                if (state->baseline >= child_baseline)
                {
                    y += state->baseline - child_baseline;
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
                height = lh_ui_linear_layout_clamp((lh_u16_t)content_height, minimum, maximum);
            }
        }
        else
        {
            lh_ui_linear_layout_get_bounds(child, lh_bool_true, &minimum, &maximum);
            width = lh_ui_linear_layout_clamp(width, minimum, maximum);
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
                width = lh_ui_linear_layout_clamp((lh_u16_t)content_width, minimum, maximum);
            }
        }
        if (x > 32767)
        {
            x = 32767;
        }
        if (y > 32767)
        {
            y = 32767;
        }
        lh_ui_rect_set(&output, (lh_s16_t)x, (lh_s16_t)y, width, height);
#if defined(LH_UI_CODE_BANKED)
        lh_ui_object_set_layout_bounds_region_2((lh_ui_object_t *)child, &output);
#else
        lh_ui_object_set_layout_bounds((lh_ui_object_t *)child, &output);
#endif

        step = (lh_u32_t)(direction == LH_UI_LAYOUT_ROW ? width : height) + gap;
        cursor = step >= 32767u - cursor ? 32767u : cursor + step;
        child = lh_ui_object_get_next_sibling(child);
    }
}

static void
lh_ui_linear_layout_place_children_simple(const lh_ui_linear_layout_place_state_t *state)
{
    lh_ui_object_t *object = state->object;
    const lh_ui_object_t *child;
    lh_ui_rect_t bounds;
    lh_s32_t x, y;
    lh_u32_t cursor = state->cursor;
    lh_u32_t step;
    lh_u16_t width, height;

    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        width = lh_ui_object_get_preferred_width(child);
        height = lh_ui_object_get_preferred_height(child);
        x = state->direction == LH_UI_LAYOUT_ROW ? (lh_s32_t)cursor : state->padding_left;
        y = state->direction == LH_UI_LAYOUT_COLUMN ? (lh_s32_t)cursor : state->padding_top;
        if (state->direction == LH_UI_LAYOUT_ROW)
        {
            if (state->alignment == LH_UI_LAYOUT_ALIGN_CENTER && height <= state->content_height)
            {
                y += (state->content_height - height) / 2;
            }
            else if (state->alignment == LH_UI_LAYOUT_ALIGN_END && height <= state->content_height)
            {
                y += state->content_height - height;
            }
            else if (state->alignment == LH_UI_LAYOUT_ALIGN_STRETCH)
            {
                height = (lh_u16_t)state->content_height;
            }
        }
        else
        {
            if (state->alignment == LH_UI_LAYOUT_ALIGN_CENTER && width <= state->content_width)
            {
                x += (state->content_width - width) / 2;
            }
            else if (state->alignment == LH_UI_LAYOUT_ALIGN_END && width <= state->content_width)
            {
                x += state->content_width - width;
            }
            else if (state->alignment == LH_UI_LAYOUT_ALIGN_STRETCH)
            {
                width = (lh_u16_t)state->content_width;
            }
        }
        if (x > 32767)
        {
            x = 32767;
        }
        if (y > 32767)
        {
            y = 32767;
        }
        lh_ui_rect_set(&bounds, (lh_s16_t)x, (lh_s16_t)y, width, height);
#if defined(LH_UI_CODE_BANKED)
        lh_ui_object_set_layout_bounds_region_2((lh_ui_object_t *)child, &bounds);
#else
        lh_ui_object_set_layout_bounds((lh_ui_object_t *)child, &bounds);
#endif
        step = (lh_u32_t)(state->direction == LH_UI_LAYOUT_ROW ? width : height) + state->gap;
        cursor = step >= 32767u - cursor ? 32767u : cursor + step;
    }
}

static void
lh_ui_linear_layout_place_children(const lh_ui_linear_layout_place_state_t *state)
{
    if (state->simple)
    {
        lh_ui_linear_layout_place_children_simple(state);
    }
    else
    {
        lh_ui_linear_layout_place_children_complex(state);
    }
}

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_2_NOINLINE static void
lh_ui_linear_layout_place_banked(void)
{
    lh_ui_linear_layout_place_children(&lh_ui_linear_layout_banked_place_state);
}
#endif

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_1_NOINLINE static void
lh_ui_linear_layout_arrange_impl(lh_ui_object_t *object)
#else
void
lh_ui_linear_layout_arrange(lh_ui_object_t *object)
#endif
{
    lh_ui_linear_layout_t *self = (lh_ui_linear_layout_t *)object;
    const lh_ui_object_t *child;
    const lh_ui_rect_t *parent_bounds = lh_ui_object_get_bounds(object);
    lh_s32_t content_width, content_height;
    lh_u32_t cursor, total_main, total_grow, total_shrink, count;
    lh_u32_t available_main, remaining_free, remaining_grow, remaining_shrink;
    lh_u32_t shrink_deficit, main_offset;
    lh_u32_t allocation_free, allocation_grow, allocation_shrink, allocation_shrink_weight;
    lh_u16_t preferred_width, preferred_height, minimum, maximum;
    lh_u16_t gap, padding_top, padding_right, padding_bottom, padding_left;
    lh_ui_layout_direction_t direction;
    lh_ui_layout_alignment_t alignment;
    const lh_ui_layout_constraints_t *constraints;
    lh_u16_t target_baseline;
    lh_bool_t horizontal, simple;

    direction = lh_ui_linear_layout_get_direction(self);
    alignment = lh_ui_linear_layout_get_alignment(self);
    gap = lh_ui_linear_layout_get_gap(self);
    padding_top = lh_ui_linear_layout_get_padding_top(self);
    padding_right = lh_ui_linear_layout_get_padding_right(self);
    padding_bottom = lh_ui_linear_layout_get_padding_bottom(self);
    padding_left = lh_ui_linear_layout_get_padding_left(self);
    horizontal = (lh_bool_t)(direction == LH_UI_LAYOUT_ROW);

    cursor = direction == LH_UI_LAYOUT_ROW ? padding_left : padding_top;
    if (cursor > 32767u)
    {
        cursor = 32767u;
    }
    content_width = (lh_s32_t)lh_ui_rect_get_width(parent_bounds) - padding_left - padding_right;
    content_height = (lh_s32_t)lh_ui_rect_get_height(parent_bounds) - padding_top - padding_bottom;
    if (content_width < 0)
    {
        content_width = 0;
    }
    if (content_height < 0)
    {
        content_height = 0;
    }

    total_main = 0;
    total_grow = 0;
    total_shrink = 0;
    count = 0;
    target_baseline = 0;
    simple = (lh_bool_t)(alignment != LH_UI_LAYOUT_ALIGN_BASELINE);
    for (child = lh_ui_object_get_first_child(object); child != lh_null;
         child = lh_ui_object_get_next_sibling(child))
    {
        if (lh_ui_object_is_collapsed(child))
        {
            continue;
        }
        lh_ui_linear_layout_get_bounds(child, horizontal, &minimum, &maximum);
        preferred_width =
            lh_ui_linear_layout_clamp(lh_ui_object_get_preferred_width(child),
                                      horizontal ? minimum : 0, horizontal ? maximum : 65535u);
        preferred_height =
            lh_ui_linear_layout_clamp(lh_ui_object_get_preferred_height(child),
                                      horizontal ? 0 : minimum, horizontal ? 65535u : maximum);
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
    available_main =
        (lh_u32_t)(lh_ui_linear_layout_get_direction(self) == LH_UI_LAYOUT_ROW ? content_width
                                                                               : content_height);
    remaining_free = available_main > total_main ? available_main - total_main : 0;
    remaining_grow = total_grow;
    shrink_deficit = total_main > available_main ? total_main - available_main : 0;
    remaining_shrink = total_shrink;

    if (total_grow != 0)
    {
#if defined(LH_UI_CODE_BANKED)
        lh_ui_linear_layout_prepare_allocation_call(object, horizontal, lh_bool_true,
                                                    &remaining_free, &remaining_grow);
#else
        lh_ui_linear_layout_prepare_allocation(object, horizontal, lh_bool_true, &remaining_free,
                                               &remaining_grow);
#endif
    }
    if (total_shrink != 0)
    {
#if defined(LH_UI_CODE_BANKED)
        lh_ui_linear_layout_prepare_allocation_call(object, horizontal, lh_bool_false,
                                                    &shrink_deficit, &remaining_shrink);
#else
        lh_ui_linear_layout_prepare_allocation(object, horizontal, lh_bool_false, &shrink_deficit,
                                               &remaining_shrink);
#endif
    }
    allocation_free = remaining_free;
    allocation_grow = remaining_grow;
    allocation_shrink = shrink_deficit;
    allocation_shrink_weight = remaining_shrink;
    main_offset = 0;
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
    cursor = main_offset >= 32767u - cursor ? 32767u : cursor + main_offset;

    lh_ui_linear_layout_place_state_t state;
    state.object = object;
    state.direction = direction;
    state.alignment = alignment;
    state.baseline = target_baseline;
    state.horizontal = horizontal;
    state.simple = simple;
    state.content_width = content_width;
    state.content_height = content_height;
    state.cursor = cursor;
    state.total_grow = total_grow;
    state.total_shrink = total_shrink;
    state.remaining_free = remaining_free;
    state.remaining_grow = remaining_grow;
    state.remaining_shrink = remaining_shrink;
    state.shrink_deficit = shrink_deficit;
    state.allocation_free = allocation_free;
    state.allocation_grow = allocation_grow;
    state.allocation_shrink = allocation_shrink;
    state.allocation_shrink_weight = allocation_shrink_weight;
    state.gap = gap;
    state.padding_top = padding_top;
    state.padding_left = padding_left;
#if defined(LH_UI_CODE_BANKED)
    lh_ui_linear_layout_banked_place_state = state;
    LH_UI_CALL_CODE_BANK(2, lh_ui_linear_layout_place_banked);
#else
    lh_ui_linear_layout_place_children(&state);
#endif
}

#if defined(LH_UI_CODE_BANKED)
static lh_ui_object_t *lh_ui_linear_layout_arrange_target;

LH_UI_CODE_BANK_1_NOINLINE static void
lh_ui_linear_layout_arrange_banked(void)
{
    lh_ui_linear_layout_arrange_impl(lh_ui_linear_layout_arrange_target);
}

void
lh_ui_linear_layout_arrange(lh_ui_object_t *object)
{
    lh_ui_linear_layout_arrange_target = object;
    LH_UI_CALL_CODE_BANK(1, lh_ui_linear_layout_arrange_banked);
}
#endif

#if defined(LH_UI_CODE_BANKED)
static const lh_ui_object_class_t lh_ui_linear_layout_class = {
    lh_null, lh_ui_linear_layout_arrange_impl,
    lh_null, lh_null,
    lh_null, lh_null,
    lh_null, lh_null,
    lh_null, lh_null};
#else
static const lh_ui_object_class_t lh_ui_linear_layout_class = {lh_null, lh_ui_linear_layout_arrange,
                                                               lh_null, lh_null,
                                                               lh_null, lh_null,
                                                               lh_null, lh_null,
                                                               lh_null, lh_null};
#endif

void
lh_ui_linear_layout_apply(lh_ui_linear_layout_t *self)
{
    lh_ui_linear_layout_arrange(lh_ui_linear_layout_get_object(self));
}

lh_ui_object_t *
lh_ui_linear_layout_get_object(lh_ui_linear_layout_t *self)
{
    return &self->object;
}

lh_ui_layout_direction_t
lh_ui_linear_layout_get_direction(const lh_ui_linear_layout_t *self)
{
    return self->direction;
}

void
lh_ui_linear_layout_set_direction_value(lh_ui_linear_layout_t *self,
                                        lh_ui_layout_direction_t direction)
{
    self->direction = direction;
}

lh_u16_t
lh_ui_linear_layout_get_gap(const lh_ui_linear_layout_t *self)
{
    return self->gap;
}

void
lh_ui_linear_layout_set_gap_value(lh_ui_linear_layout_t *self, lh_u16_t gap)
{
    self->gap = gap;
}

lh_u16_t
lh_ui_linear_layout_get_padding_top(const lh_ui_linear_layout_t *self)
{
    return self->padding_top;
}

void
lh_ui_linear_layout_set_padding_top_value(lh_ui_linear_layout_t *self, lh_u16_t value)
{
    self->padding_top = value;
}

lh_u16_t
lh_ui_linear_layout_get_padding_bottom(const lh_ui_linear_layout_t *self)
{
    return self->padding_bottom;
}

void
lh_ui_linear_layout_set_padding_bottom_value(lh_ui_linear_layout_t *self, lh_u16_t value)
{
    self->padding_bottom = value;
}

lh_u16_t
lh_ui_linear_layout_get_padding_left(const lh_ui_linear_layout_t *self)
{
    return self->padding_left;
}

void
lh_ui_linear_layout_set_padding_left_value(lh_ui_linear_layout_t *self, lh_u16_t value)
{
    self->padding_left = value;
}

lh_u16_t
lh_ui_linear_layout_get_padding_right(const lh_ui_linear_layout_t *self)
{
    return self->padding_right;
}

void
lh_ui_linear_layout_set_padding_right_value(lh_ui_linear_layout_t *self, lh_u16_t value)
{
    self->padding_right = value;
}

lh_ui_layout_alignment_t
lh_ui_linear_layout_get_alignment(const lh_ui_linear_layout_t *self)
{
    return self->alignment;
}

void
lh_ui_linear_layout_set_alignment_value(lh_ui_linear_layout_t *self,
                                        lh_ui_layout_alignment_t alignment)
{
    self->alignment = alignment;
}

lh_ui_layout_alignment_t
lh_ui_linear_layout_get_main_alignment(const lh_ui_linear_layout_t *self)
{
    return self->main_alignment;
}

void
lh_ui_linear_layout_set_main_alignment_value(lh_ui_linear_layout_t *self,
                                             lh_ui_layout_alignment_t alignment)
{
    self->main_alignment = alignment;
}

void
lh_ui_linear_layout_init(lh_ui_linear_layout_t *self, const lh_ui_rect_t *bounds,
                         lh_ui_layout_direction_t direction, lh_u16_t gap)
{
    lh_ui_object_init(lh_ui_linear_layout_get_object(self), bounds);
    lh_ui_object_set_class(lh_ui_linear_layout_get_object(self), &lh_ui_linear_layout_class);
    lh_ui_linear_layout_set_direction_value(
        self, direction == LH_UI_LAYOUT_COLUMN ? LH_UI_LAYOUT_COLUMN : LH_UI_LAYOUT_ROW);
    lh_ui_linear_layout_set_alignment_value(self, LH_UI_LAYOUT_ALIGN_START);
    lh_ui_linear_layout_set_main_alignment_value(self, LH_UI_LAYOUT_ALIGN_START);
    lh_ui_linear_layout_set_gap_value(self, gap);
    lh_ui_linear_layout_set_padding_top_value(self, 0);
    lh_ui_linear_layout_set_padding_right_value(self, 0);
    lh_ui_linear_layout_set_padding_bottom_value(self, 0);
    lh_ui_linear_layout_set_padding_left_value(self, 0);
}

void
lh_ui_linear_layout_set_direction(lh_ui_linear_layout_t *self, lh_ui_layout_direction_t direction)
{
    if (direction == LH_UI_LAYOUT_ROW || direction == LH_UI_LAYOUT_COLUMN)
    {
        if (lh_ui_linear_layout_get_direction(self) == direction)
        {
            return;
        }
        lh_ui_linear_layout_set_direction_value(self, direction);
        lh_ui_object_invalidate_layout(lh_ui_linear_layout_get_object(self));
        lh_ui_object_invalidate(lh_ui_linear_layout_get_object(self));
    }
}

void
lh_ui_linear_layout_set_gap(lh_ui_linear_layout_t *self, lh_u16_t gap)
{
    if (lh_ui_linear_layout_get_gap(self) == gap)
    {
        return;
    }
    lh_ui_linear_layout_set_gap_value(self, gap);
    lh_ui_object_invalidate_layout(lh_ui_linear_layout_get_object(self));
    lh_ui_object_invalidate(lh_ui_linear_layout_get_object(self));
}

void
lh_ui_linear_layout_set_alignment(lh_ui_linear_layout_t *self, lh_ui_layout_alignment_t alignment)
{
    if (alignment >= LH_UI_LAYOUT_ALIGN_START && alignment <= LH_UI_LAYOUT_ALIGN_BASELINE)
    {
        if (lh_ui_linear_layout_get_alignment(self) == alignment)
        {
            return;
        }
        lh_ui_linear_layout_set_alignment_value(self, alignment);
        lh_ui_object_invalidate_layout(lh_ui_linear_layout_get_object(self));
        lh_ui_object_invalidate(lh_ui_linear_layout_get_object(self));
    }
}

void
lh_ui_linear_layout_set_main_alignment(lh_ui_linear_layout_t *self,
                                       lh_ui_layout_alignment_t alignment)
{
    if (alignment >= LH_UI_LAYOUT_ALIGN_START && alignment <= LH_UI_LAYOUT_ALIGN_END)
    {
        if (lh_ui_linear_layout_get_main_alignment(self) == alignment)
        {
            return;
        }
        lh_ui_linear_layout_set_main_alignment_value(self, alignment);
        lh_ui_object_invalidate_layout(lh_ui_linear_layout_get_object(self));
        lh_ui_object_invalidate(lh_ui_linear_layout_get_object(self));
    }
}

void
lh_ui_linear_layout_set_padding(lh_ui_linear_layout_t *self, lh_u16_t top, lh_u16_t right,
                                lh_u16_t bottom, lh_u16_t left)
{
    if (lh_ui_linear_layout_get_padding_top(self) == top &&
        lh_ui_linear_layout_get_padding_right(self) == right &&
        lh_ui_linear_layout_get_padding_bottom(self) == bottom &&
        lh_ui_linear_layout_get_padding_left(self) == left)
    {
        return;
    }
    lh_ui_linear_layout_set_padding_top_value(self, top);
    lh_ui_linear_layout_set_padding_right_value(self, right);
    lh_ui_linear_layout_set_padding_bottom_value(self, bottom);
    lh_ui_linear_layout_set_padding_left_value(self, left);
    lh_ui_object_invalidate_layout(lh_ui_linear_layout_get_object(self));
    lh_ui_object_invalidate(lh_ui_linear_layout_get_object(self));
}
