/**
 * @file state.c
 * @brief Where drawing goes at one point of a list: the translate and the clips.
 */

#include <lh/core/draw/state.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_math_point_t *
lh_draw_state_get_origin(const lh_draw_state_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->origin);
}

lh_math_point_t *
lh_draw_state_get_origin_mut(lh_draw_state_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->origin);
}

const lh_math_rect_t *
lh_draw_state_get_clip(const lh_draw_state_t *self, lh_usize_t index)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->clips[index]);
}

lh_math_rect_t *
lh_draw_state_get_clip_mut(lh_draw_state_t *self, lh_usize_t index)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->clips[index]);
}

lh_usize_t
lh_draw_state_get_clip_depth(const lh_draw_state_t *self)
{
    lh_assert_runtime_ref(self);
    return self->clip_depth;
}

lh_void
lh_draw_state_set_clip_depth(lh_draw_state_t *self, lh_usize_t clip_depth)
{
    lh_assert_runtime_ref(self);
    self->clip_depth = clip_depth;
}

lh_void
lh_draw_state_init(lh_draw_state_t *self)
{
    lh_math_point_init_empty(lh_draw_state_get_origin_mut(self));
    lh_draw_state_set_clip_depth(self, 0U);
}

const lh_math_rect_t *
lh_draw_state_get_clip_top(const lh_draw_state_t *self)
{
    const lh_usize_t depth = lh_draw_state_get_clip_depth(self);
    lh_return_if(lh_math_is_zero(depth), lh_null);
    return lh_draw_state_get_clip(self, depth - 1U);
}

lh_bool_t
lh_draw_state_can_translate(const lh_draw_state_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy)
{
    /* Both the origin and the move fit s16: their sum cannot overflow an int. */
    lh_return_ifn(lh_draw_scalar_is_packable(dx) && lh_draw_scalar_is_packable(dy), lh_bool_false);
    const lh_math_point_t *origin = lh_draw_state_get_origin(self);
    return lh_draw_scalar_is_packable(lh_math_point_get_x(origin) + dx) &&
           lh_draw_scalar_is_packable(lh_math_point_get_y(origin) + dy);
}

lh_bool_t
lh_draw_state_can_unclip(const lh_draw_state_t *self)
{
    return lh_math_ne(lh_draw_state_get_clip_depth(self), 0U);
}

lh_bool_t
lh_draw_state_try_measure(const lh_draw_state_t *self, const lh_math_rect_t *rect,
                          lh_math_rect_t *out)
{
    /* The origin fits s16, so a rect that fits s16 too moves with no int overflow. */
    lh_return_ifn(lh_draw_rect_is_packable(rect), lh_bool_false);
    const lh_math_point_t *origin = lh_draw_state_get_origin(self);
    const lh_math_scalar_t ox = lh_math_point_get_x(origin);
    const lh_math_scalar_t oy = lh_math_point_get_y(origin);
    const lh_math_rect_t *clip = lh_draw_state_get_clip_top(self);
    if (ox == 0 && oy == 0)
    {
        if (lh_ptr_is_null(clip))
        {
            lh_math_rect_copy(rect, out);
            return lh_bool_true;
        }
        lh_math_rect_intersection(rect, clip, out);
        return lh_bool_true;
    }

    const lh_math_scalar_t nx = lh_math_rect_get_x(rect) + ox;
    const lh_math_scalar_t ny = lh_math_rect_get_y(rect) + oy;
    lh_return_ifn(lh_draw_scalar_is_packable(nx) && lh_draw_scalar_is_packable(ny), lh_bool_false);
    lh_math_rect_t moved;
    lh_math_rect_init(lh_addr_of(moved), nx, ny, lh_math_rect_get_width(rect),
                      lh_math_rect_get_height(rect));
    if (lh_ptr_is_null(clip))
    {
        lh_math_rect_copy(lh_addr_of(moved), out);
        return lh_bool_true;
    }
    lh_math_rect_intersection(lh_addr_of(moved), clip, out);
    return lh_bool_true;
}

lh_bool_t
lh_draw_state_try_translate(lh_draw_state_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy)
{
    lh_return_ifn(lh_draw_state_can_translate(self, dx, dy), lh_bool_false);
    lh_math_point_t *origin = lh_draw_state_get_origin_mut(self);
    lh_math_point_init(origin, lh_math_point_get_x(origin) + dx, lh_math_point_get_y(origin) + dy);
    return lh_bool_true;
}

lh_bool_t
lh_draw_state_try_unclip(lh_draw_state_t *self)
{
    lh_return_ifn(lh_draw_state_can_unclip(self), lh_bool_false);
    lh_draw_state_set_clip_depth(self, lh_draw_state_get_clip_depth(self) - 1U);
    return lh_bool_true;
}

lh_void
lh_draw_state_translate(lh_draw_state_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy)
{
    lh_runtime_check_ifn(lh_draw_state_try_translate(self, dx, dy),
                         lh_runtime_error_code_not_accepted);
}

lh_bool_t
lh_draw_state_can_clip(const lh_draw_state_t *self, const lh_math_rect_t *rect)
{
    lh_return_ifn(lh_math_lt(lh_draw_state_get_clip_depth(self), LH_DRAW_STATE_CLIP_DEPTH),
                  lh_bool_false);
    lh_math_rect_t placed;
    return lh_draw_state_try_measure(self, rect, lh_addr_of(placed));
}

lh_void
lh_draw_state_unclip(lh_draw_state_t *self)
{
    lh_runtime_check_ifn(lh_draw_state_try_unclip(self), lh_runtime_error_code_not_accepted);
}

lh_bool_t
lh_draw_state_try_clip(lh_draw_state_t *self, const lh_math_rect_t *rect)
{
    lh_return_ifn(lh_draw_state_can_clip(self, rect), lh_bool_false);
    const lh_usize_t depth = lh_draw_state_get_clip_depth(self);
    lh_draw_state_try_measure(self, rect, lh_draw_state_get_clip_mut(self, depth));
    lh_draw_state_set_clip_depth(self, depth + 1U);
    return lh_bool_true;
}

lh_bool_t
lh_draw_state_can_apply(const lh_draw_state_t *self, const lh_draw_command_t *command)
{
    switch (lh_draw_command_get_kind(command))
    {
    case lh_draw_command_kind_translate:
    {
        const lh_math_point_t *offset = lh_draw_command_get_offset(command);
        return lh_draw_state_can_translate(self, lh_math_point_get_x(offset),
                                           lh_math_point_get_y(offset));
    }
    case lh_draw_command_kind_clip:
        return lh_draw_state_can_clip(self, lh_draw_command_get_rect(command));
    case lh_draw_command_kind_unclip:
        return lh_draw_state_can_unclip(self);
    default:
        return lh_bool_true;
    }
}

lh_void
lh_draw_state_clip(lh_draw_state_t *self, const lh_math_rect_t *rect)
{
    lh_runtime_check_ifn(lh_draw_state_try_clip(self, rect), lh_runtime_error_code_not_accepted);
}

lh_bool_t
lh_draw_state_try_apply(lh_draw_state_t *self, const lh_draw_command_t *command)
{
    switch (lh_draw_command_get_kind(command))
    {
    case lh_draw_command_kind_translate:
    {
        const lh_math_point_t *offset = lh_draw_command_get_offset(command);
        return lh_draw_state_try_translate(self, lh_math_point_get_x(offset),
                                           lh_math_point_get_y(offset));
    }
    case lh_draw_command_kind_clip:
        return lh_draw_state_try_clip(self, lh_draw_command_get_rect(command));
    case lh_draw_command_kind_unclip:
        return lh_draw_state_try_unclip(self);
    default:
        return lh_bool_true;
    }
}
