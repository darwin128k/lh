/** @file state.c @brief Level-1 accessors of ::lh_ui_linear_layout_place_state_t. */

#include <lh/ui/linear/layout/place/state.h>

lh_ui_object_t *
lh_ui_linear_layout_place_state_get_object(const lh_ui_linear_layout_place_state_t *self)
{
    return self->object;
}

void
lh_ui_linear_layout_place_state_set_object(lh_ui_linear_layout_place_state_t *self,
                                           lh_ui_object_t *object)
{
    self->object = object;
}

lh_ui_layout_direction_t
lh_ui_linear_layout_place_state_get_direction(const lh_ui_linear_layout_place_state_t *self)
{
    return self->direction;
}

void
lh_ui_linear_layout_place_state_set_direction(lh_ui_linear_layout_place_state_t *self,
                                              lh_ui_layout_direction_t direction)
{
    self->direction = direction;
}

lh_ui_layout_alignment_t
lh_ui_linear_layout_place_state_get_alignment(const lh_ui_linear_layout_place_state_t *self)
{
    return self->alignment;
}

void
lh_ui_linear_layout_place_state_set_alignment(lh_ui_linear_layout_place_state_t *self,
                                              lh_ui_layout_alignment_t alignment)
{
    self->alignment = alignment;
}

lh_u16_t
lh_ui_linear_layout_place_state_get_baseline(const lh_ui_linear_layout_place_state_t *self)
{
    return self->baseline;
}

void
lh_ui_linear_layout_place_state_set_baseline(lh_ui_linear_layout_place_state_t *self,
                                             lh_u16_t baseline)
{
    self->baseline = baseline;
}

lh_bool_t
lh_ui_linear_layout_place_state_is_horizontal(const lh_ui_linear_layout_place_state_t *self)
{
    return self->horizontal;
}

void
lh_ui_linear_layout_place_state_set_horizontal(lh_ui_linear_layout_place_state_t *self,
                                               lh_bool_t horizontal)
{
    self->horizontal = horizontal;
}

lh_bool_t
lh_ui_linear_layout_place_state_is_simple(const lh_ui_linear_layout_place_state_t *self)
{
    return self->simple;
}

void
lh_ui_linear_layout_place_state_set_simple(lh_ui_linear_layout_place_state_t *self,
                                           lh_bool_t simple)
{
    self->simple = simple;
}

lh_s32_t
lh_ui_linear_layout_place_state_get_content_width(const lh_ui_linear_layout_place_state_t *self)
{
    return self->content_width;
}

void
lh_ui_linear_layout_place_state_set_content_width(lh_ui_linear_layout_place_state_t *self,
                                                  lh_s32_t content_width)
{
    self->content_width = content_width;
}

lh_s32_t
lh_ui_linear_layout_place_state_get_content_height(const lh_ui_linear_layout_place_state_t *self)
{
    return self->content_height;
}

void
lh_ui_linear_layout_place_state_set_content_height(lh_ui_linear_layout_place_state_t *self,
                                                   lh_s32_t content_height)
{
    self->content_height = content_height;
}

lh_u32_t
lh_ui_linear_layout_place_state_get_cursor(const lh_ui_linear_layout_place_state_t *self)
{
    return self->cursor;
}

void
lh_ui_linear_layout_place_state_set_cursor(lh_ui_linear_layout_place_state_t *self, lh_u32_t cursor)
{
    self->cursor = cursor;
}

lh_u32_t
lh_ui_linear_layout_place_state_get_total_grow(const lh_ui_linear_layout_place_state_t *self)
{
    return self->total_grow;
}

void
lh_ui_linear_layout_place_state_set_total_grow(lh_ui_linear_layout_place_state_t *self,
                                               lh_u32_t total_grow)
{
    self->total_grow = total_grow;
}

lh_u32_t
lh_ui_linear_layout_place_state_get_total_shrink(const lh_ui_linear_layout_place_state_t *self)
{
    return self->total_shrink;
}

void
lh_ui_linear_layout_place_state_set_total_shrink(lh_ui_linear_layout_place_state_t *self,
                                                 lh_u32_t total_shrink)
{
    self->total_shrink = total_shrink;
}

lh_u32_t
lh_ui_linear_layout_place_state_get_remaining_free(const lh_ui_linear_layout_place_state_t *self)
{
    return self->remaining_free;
}

void
lh_ui_linear_layout_place_state_set_remaining_free(lh_ui_linear_layout_place_state_t *self,
                                                   lh_u32_t remaining_free)
{
    self->remaining_free = remaining_free;
}

lh_u32_t
lh_ui_linear_layout_place_state_get_remaining_grow(const lh_ui_linear_layout_place_state_t *self)
{
    return self->remaining_grow;
}

void
lh_ui_linear_layout_place_state_set_remaining_grow(lh_ui_linear_layout_place_state_t *self,
                                                   lh_u32_t remaining_grow)
{
    self->remaining_grow = remaining_grow;
}

lh_u32_t
lh_ui_linear_layout_place_state_get_remaining_shrink(const lh_ui_linear_layout_place_state_t *self)
{
    return self->remaining_shrink;
}

void
lh_ui_linear_layout_place_state_set_remaining_shrink(lh_ui_linear_layout_place_state_t *self,
                                                     lh_u32_t remaining_shrink)
{
    self->remaining_shrink = remaining_shrink;
}

lh_u32_t
lh_ui_linear_layout_place_state_get_shrink_deficit(const lh_ui_linear_layout_place_state_t *self)
{
    return self->shrink_deficit;
}

void
lh_ui_linear_layout_place_state_set_shrink_deficit(lh_ui_linear_layout_place_state_t *self,
                                                   lh_u32_t shrink_deficit)
{
    self->shrink_deficit = shrink_deficit;
}

lh_u32_t
lh_ui_linear_layout_place_state_get_allocation_free(const lh_ui_linear_layout_place_state_t *self)
{
    return self->allocation_free;
}

void
lh_ui_linear_layout_place_state_set_allocation_free(lh_ui_linear_layout_place_state_t *self,
                                                    lh_u32_t allocation_free)
{
    self->allocation_free = allocation_free;
}

lh_u32_t
lh_ui_linear_layout_place_state_get_allocation_grow(const lh_ui_linear_layout_place_state_t *self)
{
    return self->allocation_grow;
}

void
lh_ui_linear_layout_place_state_set_allocation_grow(lh_ui_linear_layout_place_state_t *self,
                                                    lh_u32_t allocation_grow)
{
    self->allocation_grow = allocation_grow;
}

lh_u32_t
lh_ui_linear_layout_place_state_get_allocation_shrink(const lh_ui_linear_layout_place_state_t *self)
{
    return self->allocation_shrink;
}

void
lh_ui_linear_layout_place_state_set_allocation_shrink(lh_ui_linear_layout_place_state_t *self,
                                                      lh_u32_t allocation_shrink)
{
    self->allocation_shrink = allocation_shrink;
}

lh_u32_t
lh_ui_linear_layout_place_state_get_allocation_shrink_weight(
    const lh_ui_linear_layout_place_state_t *self)
{
    return self->allocation_shrink_weight;
}

void
lh_ui_linear_layout_place_state_set_allocation_shrink_weight(
    lh_ui_linear_layout_place_state_t *self, lh_u32_t allocation_shrink_weight)
{
    self->allocation_shrink_weight = allocation_shrink_weight;
}

lh_u16_t
lh_ui_linear_layout_place_state_get_gap(const lh_ui_linear_layout_place_state_t *self)
{
    return self->gap;
}

void
lh_ui_linear_layout_place_state_set_gap(lh_ui_linear_layout_place_state_t *self, lh_u16_t gap)
{
    self->gap = gap;
}

lh_u16_t
lh_ui_linear_layout_place_state_get_padding_top(const lh_ui_linear_layout_place_state_t *self)
{
    return self->padding_top;
}

void
lh_ui_linear_layout_place_state_set_padding_top(lh_ui_linear_layout_place_state_t *self,
                                                lh_u16_t padding_top)
{
    self->padding_top = padding_top;
}

lh_u16_t
lh_ui_linear_layout_place_state_get_padding_left(const lh_ui_linear_layout_place_state_t *self)
{
    return self->padding_left;
}

void
lh_ui_linear_layout_place_state_set_padding_left(lh_ui_linear_layout_place_state_t *self,
                                                 lh_u16_t padding_left)
{
    self->padding_left = padding_left;
}
