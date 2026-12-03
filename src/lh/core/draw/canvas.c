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

const lh_math_point_t *
lh_draw_canvas_get_origin(const lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->origin);
}

lh_math_point_t *
lh_draw_canvas_get_origin_mut(lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->origin);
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

const lh_math_rect_t *
lh_draw_canvas_get_clip(const lh_draw_canvas_t *self, lh_usize_t index)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->clips[index]);
}

lh_math_rect_t *
lh_draw_canvas_get_clip_mut(lh_draw_canvas_t *self, lh_usize_t index)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->clips[index]);
}

lh_usize_t
lh_draw_canvas_get_clip_depth(const lh_draw_canvas_t *self)
{
    lh_assert_runtime_ref(self);
    return self->clip_depth;
}

lh_void
lh_draw_canvas_set_clip_depth(lh_draw_canvas_t *self, lh_usize_t clip_depth)
{
    lh_assert_runtime_ref(self);
    self->clip_depth = clip_depth;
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
    lh_math_point_init_empty(lh_draw_canvas_get_origin_mut(self));
    lh_math_rect_init_empty(lh_draw_canvas_get_ink_mut(self));
    lh_draw_canvas_set_clip_depth(self, 0U);
}

const lh_math_rect_t *
lh_draw_canvas_get_clip_top(const lh_draw_canvas_t *self)
{
    const lh_usize_t depth = lh_draw_canvas_get_clip_depth(self);
    lh_return_if(lh_math_is_zero(depth), lh_null);
    return lh_draw_canvas_get_clip(self, depth - 1U);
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
lh_draw_canvas_try_measure(const lh_draw_canvas_t *self, const lh_math_rect_t *rect,
                           lh_math_rect_t *out)
{
    /* The origin fits s16, so a rect that fits s16 too moves with no int overflow. */
    lh_return_ifn(lh_draw_rect_is_packable(rect), lh_bool_false);
    const lh_math_point_t *origin = lh_draw_canvas_get_origin(self);
    lh_math_rect_t moved;
    lh_math_rect_offset(rect, lh_math_point_get_x(origin), lh_math_point_get_y(origin),
                        lh_addr_of(moved));
    lh_return_ifn(lh_draw_rect_is_packable(lh_addr_of(moved)), lh_bool_false);

    const lh_math_rect_t *clip = lh_draw_canvas_get_clip_top(self);
    if (lh_ptr_is_null(clip))
    {
        *out = moved;
        return lh_bool_true;
    }
    lh_math_rect_intersection(lh_addr_of(moved), clip, out);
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

lh_void
lh_draw_canvas_end_chunk(lh_draw_canvas_t *self)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_end_chunk(self), lh_runtime_error_code_not_accepted);
}

lh_bool_t
lh_draw_canvas_try_fill_rect(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_math_rect_t placed;
    lh_return_ifn(lh_draw_canvas_try_measure(self, rect, lh_addr_of(placed)), lh_bool_false);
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
lh_draw_canvas_try_translate(lh_draw_canvas_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy)
{
    /* Both the origin and the move fit s16: their sum cannot overflow an int. */
    lh_return_ifn(lh_draw_scalar_is_packable(dx) && lh_draw_scalar_is_packable(dy), lh_bool_false);
    const lh_math_point_t *origin = lh_draw_canvas_get_origin(self);
    lh_math_point_t moved;
    lh_math_point_init(lh_addr_of(moved), lh_math_point_get_x(origin) + dx,
                       lh_math_point_get_y(origin) + dy);
    lh_return_ifn(lh_draw_point_is_packable(lh_addr_of(moved)), lh_bool_false);

    lh_draw_command_t command;
    lh_draw_command_init_translate(lh_addr_of(command), dx, dy);
    lh_return_ifn(lh_draw_canvas_try_write_command(self, lh_addr_of(command)), lh_bool_false);
    *lh_draw_canvas_get_origin_mut(self) = moved;
    return lh_bool_true;
}

lh_bool_t
lh_draw_canvas_try_clip(lh_draw_canvas_t *self, const lh_math_rect_t *rect)
{
    const lh_usize_t depth = lh_draw_canvas_get_clip_depth(self);
    lh_return_ifn(lh_math_lt(depth, LH_DRAW_CANVAS_CLIP_DEPTH), lh_bool_false);
    lh_math_rect_t placed;
    lh_return_ifn(lh_draw_canvas_try_measure(self, rect, lh_addr_of(placed)), lh_bool_false);

    lh_draw_command_t command;
    lh_draw_command_init_clip(lh_addr_of(command), rect);
    lh_return_ifn(lh_draw_canvas_try_write_command(self, lh_addr_of(command)), lh_bool_false);
    *lh_draw_canvas_get_clip_mut(self, depth) = placed;
    lh_draw_canvas_set_clip_depth(self, depth + 1U);
    return lh_bool_true;
}

lh_bool_t
lh_draw_canvas_try_unclip(lh_draw_canvas_t *self)
{
    const lh_usize_t depth = lh_draw_canvas_get_clip_depth(self);
    lh_return_if(lh_math_is_zero(depth), lh_bool_false);

    lh_draw_command_t command;
    lh_draw_command_init_unclip(lh_addr_of(command));
    lh_return_ifn(lh_draw_canvas_try_write_command(self, lh_addr_of(command)), lh_bool_false);
    lh_draw_canvas_set_clip_depth(self, depth - 1U);
    return lh_bool_true;
}

lh_void
lh_draw_canvas_fill_rect(lh_draw_canvas_t *self, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_runtime_check_ifn(lh_draw_canvas_try_fill_rect(self, rect, color),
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
