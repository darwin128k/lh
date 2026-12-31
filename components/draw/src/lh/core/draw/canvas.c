/**
 * @file canvas.c
 * @brief Record drawing commands into a display list.
 */

#include <lh/core/draw/canvas.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_array_t *
lh_draw_canvas_get_target(const lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return self->target;
}

lh_array_t *
lh_draw_canvas_get_target_mut(lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return self->target;
}

lh_void
lh_draw_canvas_set_target(lh_draw_canvas_t *self, lh_array_t *target)
{
    lh_assert_runtime_ref(self);
    self->target = target;
}

lh_usize_t
lh_draw_canvas_get_chunk_begin(const lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return self->chunk_begin;
}

lh_void
lh_draw_canvas_set_chunk_begin(lh_draw_canvas_t *self, lh_usize_t chunk_begin)
{
    lh_assert_runtime_ref(self);
    self->chunk_begin = chunk_begin;
}

lh_bool_t
lh_draw_canvas_is_open(const lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return self->open;
}

lh_void
lh_draw_canvas_set_open(lh_draw_canvas_t *self, lh_bool_t open)
{
    lh_assert_runtime_ref(self);
    self->open = open;
}

lh_draw_chunk_flags_t
lh_draw_canvas_get_flags(const lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return self->flags;
}

lh_void
lh_draw_canvas_set_flags(lh_draw_canvas_t *self, lh_draw_chunk_flags_t flags)
{
    lh_assert_runtime_ref(self);
    self->flags = flags;
}

const lh_math_rect_t *
lh_draw_canvas_get_ink(const lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->ink);
}

lh_math_rect_t *
lh_draw_canvas_get_ink_mut(lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->ink);
}

const lh_draw_state_t *
lh_draw_canvas_get_state(const lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->state);
}

lh_draw_state_t *
lh_draw_canvas_get_state_mut(lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->state);
}

lh_void
lh_draw_canvas_init(lh_draw_canvas_t *self, lh_array_t *target)
{
    lh_assert_runtime_ifn(lh_math_eq(lh_array_get_type_size(target), 1U),
                          lh_runtime_error_code_type_size_mismatch);
    lh_draw_canvas_set_target(self, target);
    lh_draw_canvas_set_chunk_begin(self, 0U);
    lh_draw_canvas_set_open(self, lh_bool_false);
    lh_draw_canvas_set_flags(self, LH_DRAW_CHUNK_FLAG_NONE);
    lh_math_rect_init_empty(lh_draw_canvas_get_ink_mut(self));
    lh_draw_state_init(lh_draw_canvas_get_state_mut(self));
}

lh_usize_t
lh_draw_canvas_get_chunk_size(const lh_draw_canvas_t *self)
{
    return lh_array_get_size(lh_draw_canvas_get_target(self)) -
           lh_draw_canvas_get_chunk_begin(self) - LH_DRAW_CHUNK_HEADER_PACKED_SIZE;
}

lh_bool_t
lh_draw_canvas_try_begin_chunk(lh_draw_canvas_t *self, lh_draw_chunk_flags_t flags)
{
    lh_return_if(lh_draw_canvas_is_open(self), lh_bool_false);
    lh_array_t *target = lh_draw_canvas_get_target_mut(self);
    const lh_usize_t begin = lh_array_get_size(target);
    /* Zeros for now: ending the chunk writes the real header over them. */
    lh_byte_t header[LH_DRAW_CHUNK_HEADER_PACKED_SIZE] = {0U};
    lh_return_ifn(lh_array_try_push_back_of(target, header, LH_DRAW_CHUNK_HEADER_PACKED_SIZE),
                  lh_bool_false);

    lh_draw_canvas_set_chunk_begin(self, begin);
    lh_draw_canvas_set_open(self, lh_bool_true);
    lh_draw_canvas_set_flags(self, flags);
    lh_math_rect_init_empty(lh_draw_canvas_get_ink_mut(self));
    return lh_bool_true;
}

lh_bool_t
lh_draw_canvas_try_write_command(lh_draw_canvas_t *self, const lh_draw_command_t *command)
{
    lh_return_ifn(lh_draw_canvas_is_open(self), lh_bool_false);
    lh_return_ifn(lh_draw_command_is_packable(command), lh_bool_false);
    const lh_usize_t size = lh_draw_command_get_packed_size(command);
    lh_return_if(
        lh_math_gt(lh_draw_canvas_get_chunk_size(self) + size, LH_DRAW_CHUNK_HEADER_MAX_SIZE),
        lh_bool_false);

    lh_byte_t bytes[LH_DRAW_COMMAND_MAX_PACKED_SIZE];
    lh_draw_command_pack(command, bytes);
    return lh_array_try_push_back_of(lh_draw_canvas_get_target_mut(self), bytes, size);
}

lh_void
lh_draw_canvas_begin_chunk(lh_draw_canvas_t *self, lh_draw_chunk_flags_t flags)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_begin_chunk(self, flags),
                         lh_runtime_error_code_not_accepted);
}

lh_bool_t
lh_draw_canvas_try_end_chunk(lh_draw_canvas_t *self)
{
    lh_return_ifn(lh_draw_canvas_is_open(self), lh_bool_false);
    /* Every recording call kept the size within a u16 and the ink within the format. */
    lh_draw_chunk_header_t header;
    lh_draw_chunk_header_init(lh_addr_of(header),
                              lh_cast_static(lh_u16_t, lh_draw_canvas_get_chunk_size(self)),
                              lh_draw_canvas_get_ink(self), lh_draw_canvas_get_flags(self));
    lh_draw_chunk_header_pack(
        lh_addr_of(header),
        lh_cast_static(lh_byte_ptr, lh_array_get_ptr(lh_draw_canvas_get_target_mut(self),
                                                     lh_draw_canvas_get_chunk_begin(self))));
    lh_draw_canvas_set_open(self, lh_bool_false);
    return lh_bool_true;
}

lh_bool_t
lh_draw_canvas_try_write_state(lh_draw_canvas_t *self, const lh_draw_command_t *command)
{
    lh_return_ifn(lh_draw_command_is_state(command), lh_bool_false);
    lh_return_ifn(lh_draw_state_can_apply(lh_draw_canvas_get_state(self), command), lh_bool_false);
    lh_return_ifn(lh_draw_canvas_try_write_command(self, command), lh_bool_false);
    lh_draw_state_try_apply(lh_draw_canvas_get_state_mut(self), command);
    lh_draw_canvas_set_flags(self,
                             lh_bit_or(lh_draw_canvas_get_flags(self), LH_DRAW_CHUNK_FLAG_STATE));
    return lh_bool_true;
}

lh_void
lh_draw_canvas_end_chunk(lh_draw_canvas_t *self)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_end_chunk(self), lh_runtime_error_code_not_accepted);
}

lh_bool_t
lh_draw_canvas_try_fill_rect(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_math_rect_t placed;
    lh_return_ifn(
        lh_draw_state_try_measure(lh_draw_canvas_get_state(self), rect, lh_addr_of(placed)),
        lh_bool_false);
    lh_math_rect_t ink;
    lh_math_rect_union(lh_draw_canvas_get_ink(self), lh_addr_of(placed), lh_addr_of(ink));
    lh_return_ifn(lh_draw_rect_is_packable(lh_addr_of(ink)), lh_bool_false);

    lh_draw_command_t command;
    lh_draw_command_init_fill_rect(lh_addr_of(command), rect, color);
    lh_return_ifn(lh_draw_canvas_try_write_command(self, lh_addr_of(command)), lh_bool_false);
    *lh_draw_canvas_get_ink_mut(self) = ink;
    return lh_bool_true;
}

lh_bool_t
lh_draw_canvas_try_blit(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t image_index)
{
    lh_math_rect_t placed;
    lh_return_ifn(
        lh_draw_state_try_measure(lh_draw_canvas_get_state(self), rect, lh_addr_of(placed)),
        lh_bool_false);
    lh_math_rect_t ink;
    lh_math_rect_union(lh_draw_canvas_get_ink(self), lh_addr_of(placed), lh_addr_of(ink));
    lh_return_ifn(lh_draw_rect_is_packable(lh_addr_of(ink)), lh_bool_false);

    lh_draw_command_t command;
    lh_draw_command_init_blit(lh_addr_of(command), rect, image_index);
    lh_return_ifn(lh_draw_canvas_try_write_command(self, lh_addr_of(command)), lh_bool_false);
    *lh_draw_canvas_get_ink_mut(self) = ink;
    return lh_bool_true;
}

lh_bool_t
lh_draw_canvas_try_blit_mask(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u32_t color,
                             lh_u16_t mask_index)
{
    lh_math_rect_t placed;
    lh_return_ifn(
        lh_draw_state_try_measure(lh_draw_canvas_get_state(self), rect, lh_addr_of(placed)),
        lh_bool_false);
    lh_math_rect_t ink;
    lh_math_rect_union(lh_draw_canvas_get_ink(self), lh_addr_of(placed), lh_addr_of(ink));
    lh_return_ifn(lh_draw_rect_is_packable(lh_addr_of(ink)), lh_bool_false);

    lh_draw_command_t command;
    lh_draw_command_init_blit_mask(lh_addr_of(command), rect, color, mask_index);
    lh_return_ifn(lh_draw_canvas_try_write_command(self, lh_addr_of(command)), lh_bool_false);
    *lh_draw_canvas_get_ink_mut(self) = ink;
    return lh_bool_true;
}

lh_bool_t
lh_draw_canvas_try_fill_round(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t radius,
                              lh_u32_t color)
{
    lh_math_rect_t placed;
    lh_return_ifn(
        lh_draw_state_try_measure(lh_draw_canvas_get_state(self), rect, lh_addr_of(placed)),
        lh_bool_false);
    lh_math_rect_t ink;
    lh_math_rect_union(lh_draw_canvas_get_ink(self), lh_addr_of(placed), lh_addr_of(ink));
    lh_return_ifn(lh_draw_rect_is_packable(lh_addr_of(ink)), lh_bool_false);

    lh_draw_command_t command;
    lh_draw_command_init_fill_round(lh_addr_of(command), rect, radius, color);
    lh_return_ifn(lh_draw_canvas_try_write_command(self, lh_addr_of(command)), lh_bool_false);
    *lh_draw_canvas_get_ink_mut(self) = ink;
    return lh_bool_true;
}

lh_bool_t
lh_draw_canvas_try_border(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t thickness,
                          lh_u32_t color)
{
    lh_math_rect_t placed;
    lh_return_ifn(
        lh_draw_state_try_measure(lh_draw_canvas_get_state(self), rect, lh_addr_of(placed)),
        lh_bool_false);
    lh_math_rect_t ink;
    lh_math_rect_union(lh_draw_canvas_get_ink(self), lh_addr_of(placed), lh_addr_of(ink));
    lh_return_ifn(lh_draw_rect_is_packable(lh_addr_of(ink)), lh_bool_false);

    lh_draw_command_t command;
    lh_draw_command_init_border(lh_addr_of(command), rect, thickness, color);
    lh_return_ifn(lh_draw_canvas_try_write_command(self, lh_addr_of(command)), lh_bool_false);
    *lh_draw_canvas_get_ink_mut(self) = ink;
    return lh_bool_true;
}

lh_bool_t
lh_draw_canvas_try_translate(lh_draw_canvas_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy)
{
    lh_draw_command_t command;
    lh_draw_command_init_translate(lh_addr_of(command), dx, dy);
    return lh_draw_canvas_try_write_state(self, lh_addr_of(command));
}

lh_bool_t
lh_draw_canvas_try_clip(lh_draw_canvas_t *self, const lh_math_rect_t *rect)
{
    lh_draw_command_t command;
    lh_draw_command_init_clip(lh_addr_of(command), rect);
    return lh_draw_canvas_try_write_state(self, lh_addr_of(command));
}

lh_bool_t
lh_draw_canvas_try_unclip(lh_draw_canvas_t *self)
{
    lh_draw_command_t command;
    lh_draw_command_init_unclip(lh_addr_of(command));
    return lh_draw_canvas_try_write_state(self, lh_addr_of(command));
}

lh_void
lh_draw_canvas_fill_rect(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_fill_rect(self, rect, color),
                         lh_runtime_error_code_not_accepted);
}

lh_void
lh_draw_canvas_blit(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t image_index)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_blit(self, rect, image_index),
                         lh_runtime_error_code_not_accepted);
}

lh_void
lh_draw_canvas_blit_mask(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u32_t color,
                         lh_u16_t mask_index)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_blit_mask(self, rect, color, mask_index),
                         lh_runtime_error_code_not_accepted);
}

lh_void
lh_draw_canvas_fill_round(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t radius,
                          lh_u32_t color)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_fill_round(self, rect, radius, color),
                         lh_runtime_error_code_not_accepted);
}

lh_void
lh_draw_canvas_border(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u16_t thickness,
                      lh_u32_t color)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_border(self, rect, thickness, color),
                         lh_runtime_error_code_not_accepted);
}

lh_void
lh_draw_canvas_translate(lh_draw_canvas_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_translate(self, dx, dy),
                         lh_runtime_error_code_not_accepted);
}

lh_void
lh_draw_canvas_clip(lh_draw_canvas_t *self, const lh_math_rect_t *rect)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_clip(self, rect), lh_runtime_error_code_not_accepted);
}

lh_void
lh_draw_canvas_unclip(lh_draw_canvas_t *self)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_unclip(self), lh_runtime_error_code_not_accepted);
}

lh_bool_t
lh_draw_canvas_is_rect_visible(const lh_draw_canvas_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(rect);
    const lh_draw_state_t *state = lh_draw_canvas_get_state(self);
    const lh_usize_t depth = lh_draw_state_get_clip_depth(state);
    if (depth == 0U)
    {
        return lh_bool_true;
    }

    const lh_math_point_t *origin = lh_draw_state_get_origin(state);
    lh_math_rect_t shifted;
    lh_math_rect_init(lh_addr_of(shifted),
                      lh_math_rect_get_x(rect) + lh_math_point_get_x(origin),
                      lh_math_rect_get_y(rect) + lh_math_point_get_y(origin),
                      lh_math_rect_get_width(rect), lh_math_rect_get_height(rect));

    for (lh_usize_t i = 0U; i < depth; ++i)
    {
        if (!lh_math_rect_intersects(lh_addr_of(shifted), lh_draw_state_get_clip(state, i)))
        {
            return lh_bool_false;
        }
    }
    return lh_bool_true;
}
