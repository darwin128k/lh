/**
 * @file machine.c
 * @brief Play a display list on a backend.
 */

#include <lh/core/draw/machine.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_draw_backend_t *
lh_draw_machine_get_backend(const lh_draw_machine_t *self)
{
    lh_assert_runtime_ref(self);
    return self->backend;
}

lh_void
lh_draw_machine_set_backend(lh_draw_machine_t *self, const lh_draw_backend_t *backend)
{
    lh_assert_runtime_ref(self);
    self->backend = backend;
}

lh_ptr
lh_draw_machine_get_context(const lh_draw_machine_t *self)
{
    lh_assert_runtime_ref(self);
    return self->context;
}

lh_void
lh_draw_machine_set_context(lh_draw_machine_t *self, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->context = context;
}

const lh_draw_state_t *
lh_draw_machine_get_state(const lh_draw_machine_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->state);
}

lh_draw_state_t *
lh_draw_machine_get_state_mut(lh_draw_machine_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->state);
}

const lh_math_rect_t *
lh_draw_machine_get_damage(const lh_draw_machine_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->damage);
}

lh_math_rect_t *
lh_draw_machine_get_damage_mut(lh_draw_machine_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->damage);
}

lh_void
lh_draw_machine_set_damage(lh_draw_machine_t *self, const lh_math_rect_t *damage)
{
    lh_math_rect_copy(damage, lh_draw_machine_get_damage_mut(self));
}

const lh_draw_image_t *
lh_draw_machine_get_images(const lh_draw_machine_t *self)
{
    lh_assert_runtime_ref(self);
    return self->images;
}

lh_void
lh_draw_machine_set_images(lh_draw_machine_t *self, const lh_draw_image_t *images)
{
    lh_assert_runtime_ref(self);
    self->images = images;
}

lh_usize_t
lh_draw_machine_get_image_count(const lh_draw_machine_t *self)
{
    lh_assert_runtime_ref(self);
    return self->image_count;
}

lh_void
lh_draw_machine_set_image_count(lh_draw_machine_t *self, lh_usize_t image_count)
{
    lh_assert_runtime_ref(self);
    self->image_count = image_count;
}

const lh_draw_mask_t *
lh_draw_machine_get_masks(const lh_draw_machine_t *self)
{
    lh_assert_runtime_ref(self);
    return self->masks;
}

lh_void
lh_draw_machine_set_masks(lh_draw_machine_t *self, const lh_draw_mask_t *masks)
{
    lh_assert_runtime_ref(self);
    self->masks = masks;
}

lh_usize_t
lh_draw_machine_get_mask_count(const lh_draw_machine_t *self)
{
    lh_assert_runtime_ref(self);
    return self->mask_count;
}

lh_void
lh_draw_machine_set_mask_count(lh_draw_machine_t *self, lh_usize_t mask_count)
{
    lh_assert_runtime_ref(self);
    self->mask_count = mask_count;
}

lh_void
lh_draw_machine_init(lh_draw_machine_t *self, const lh_draw_backend_t *backend, lh_ptr context)
{
    lh_draw_machine_set_backend(self, backend);
    lh_draw_machine_set_context(self, context);
    lh_draw_state_init(lh_draw_machine_get_state_mut(self));
    lh_math_rect_init_empty(lh_draw_machine_get_damage_mut(self));
    lh_draw_machine_set_images(self, lh_null);
    lh_draw_machine_set_image_count(self, 0U);
    lh_draw_machine_set_masks(self, lh_null);
    lh_draw_machine_set_mask_count(self, 0U);
}

lh_bool_t
lh_draw_machine_try_run_command(lh_draw_machine_t *self, const lh_draw_command_t *command)
{
    switch (lh_draw_command_get_kind(command))
    {
    case lh_draw_command_kind_fill_rect:
    {
        lh_math_rect_t placed;
        lh_return_ifn(lh_draw_state_try_measure(lh_draw_machine_get_state(self),
                                                lh_draw_command_get_rect(command),
                                                lh_addr_of(placed)),
                      lh_bool_false);
        lh_math_rect_t visible;
        lh_return_ifn(lh_math_rect_try_get_intersection(lh_addr_of(placed),
                                                        lh_draw_machine_get_damage(self),
                                                        lh_addr_of(visible)),
                      lh_bool_true);
        lh_draw_backend_fill_rect(lh_draw_machine_get_backend(self),
                                  lh_draw_machine_get_context(self), lh_addr_of(visible),
                                  lh_draw_command_get_color(command));
        return lh_bool_true;
    }
    case lh_draw_command_kind_blit:
    {
        const lh_u16_t index = lh_draw_command_get_image_index(command);
        lh_return_ifn(
            lh_math_lt(lh_cast_static(lh_usize_t, index), lh_draw_machine_get_image_count(self)),
            lh_bool_false);
        lh_math_rect_t placed;
        lh_return_ifn(lh_draw_state_try_measure(lh_draw_machine_get_state(self),
                                                lh_draw_command_get_rect(command),
                                                lh_addr_of(placed)),
                      lh_bool_false);
        lh_math_rect_t visible;
        lh_return_ifn(lh_math_rect_try_get_intersection(lh_addr_of(placed),
                                                        lh_draw_machine_get_damage(self),
                                                        lh_addr_of(visible)),
                      lh_bool_true);
        lh_math_rect_t src;
        lh_math_rect_init(
            &src, lh_math_rect_get_x(lh_addr_of(visible)) - lh_math_rect_get_x(lh_addr_of(placed)),
            lh_math_rect_get_y(lh_addr_of(visible)) - lh_math_rect_get_y(lh_addr_of(placed)),
            lh_math_rect_get_width(lh_addr_of(visible)),
            lh_math_rect_get_height(lh_addr_of(visible)));
        lh_draw_backend_blit(lh_draw_machine_get_backend(self), lh_draw_machine_get_context(self),
                             lh_draw_machine_get_images(self) + index, lh_addr_of(src),
                             lh_addr_of(visible));
        return lh_bool_true;
    }
    case lh_draw_command_kind_blit_mask:
    {
        const lh_u16_t index = lh_draw_command_get_image_index(command);
        lh_return_ifn(
            lh_math_lt(lh_cast_static(lh_usize_t, index), lh_draw_machine_get_mask_count(self)),
            lh_bool_false);
        lh_math_rect_t placed;
        lh_return_ifn(lh_draw_state_try_measure(lh_draw_machine_get_state(self),
                                                lh_draw_command_get_rect(command),
                                                lh_addr_of(placed)),
                      lh_bool_false);
        lh_math_rect_t visible;
        lh_return_ifn(lh_math_rect_try_get_intersection(lh_addr_of(placed),
                                                        lh_draw_machine_get_damage(self),
                                                        lh_addr_of(visible)),
                      lh_bool_true);
        lh_math_rect_t src;
        lh_math_rect_init(
            &src, lh_math_rect_get_x(lh_addr_of(visible)) - lh_math_rect_get_x(lh_addr_of(placed)),
            lh_math_rect_get_y(lh_addr_of(visible)) - lh_math_rect_get_y(lh_addr_of(placed)),
            lh_math_rect_get_width(lh_addr_of(visible)),
            lh_math_rect_get_height(lh_addr_of(visible)));
        lh_draw_backend_blit_mask(lh_draw_machine_get_backend(self),
                                  lh_draw_machine_get_context(self),
                                  lh_draw_machine_get_masks(self) + index, lh_addr_of(src),
                                  lh_addr_of(visible), lh_draw_command_get_color(command));
        return lh_bool_true;
    }
    case lh_draw_command_kind_fill_round:
    {
        lh_math_rect_t placed;
        lh_return_ifn(lh_draw_state_try_measure(lh_draw_machine_get_state(self),
                                                lh_draw_command_get_rect(command),
                                                lh_addr_of(placed)),
                      lh_bool_false);
        lh_math_rect_t visible;
        lh_return_ifn(lh_math_rect_try_get_intersection(lh_addr_of(placed),
                                                        lh_draw_machine_get_damage(self),
                                                        lh_addr_of(visible)),
                      lh_bool_true);
        lh_draw_backend_fill_round(lh_draw_machine_get_backend(self),
                                   lh_draw_machine_get_context(self), lh_addr_of(placed),
                                   lh_addr_of(visible), lh_draw_command_get_radius(command),
                                   lh_draw_command_get_color(command));
        return lh_bool_true;
    }

    case lh_draw_command_kind_border:
    {
        lh_math_rect_t placed;
        lh_return_ifn(lh_draw_state_try_measure(lh_draw_machine_get_state(self),
                                                lh_draw_command_get_rect(command),
                                                lh_addr_of(placed)),
                      lh_bool_false);
        lh_math_rect_t visible;
        lh_return_ifn(lh_math_rect_try_get_intersection(lh_addr_of(placed),
                                                        lh_draw_machine_get_damage(self),
                                                        lh_addr_of(visible)),
                      lh_bool_true);
        lh_draw_backend_border(lh_draw_machine_get_backend(self), lh_draw_machine_get_context(self),
                               lh_addr_of(placed), lh_addr_of(visible),
                               lh_draw_command_get_radius(command),
                               lh_draw_command_get_color(command));
        return lh_bool_true;
    }
    case lh_draw_command_kind_translate:
    case lh_draw_command_kind_clip:
    case lh_draw_command_kind_unclip:
        return lh_draw_state_try_apply(lh_draw_machine_get_state_mut(self), command);
    default:
        return lh_bool_false;
    }
}

lh_vm_result_t
lh_draw_machine_step(lh_draw_machine_t *self, const lh_byte_t *instruction, lh_usize_t remaining,
                     lh_usize_t *next_pc, lh_bool_t draws)
{
    lh_draw_command_t command;
    const lh_usize_t consumed =
        lh_draw_command_try_unpack_size(lh_addr_of(command), instruction, remaining);
    lh_return_if(consumed == 0U, lh_vm_result_fault);

    *next_pc += consumed;
    const lh_bool_t ok =
        draws ? lh_draw_machine_try_run_command(self, lh_addr_of(command))
              : lh_draw_state_try_apply(lh_draw_machine_get_state_mut(self), lh_addr_of(command));
    return ok ? lh_vm_result_continue : lh_vm_result_fault;
}

lh_vm_result_t
lh_draw_machine_step_draw(lh_ptr context, const lh_byte_t *instruction, lh_usize_t remaining,
                          lh_usize_t *next_pc)
{
    return lh_draw_machine_step(lh_cast_static(lh_draw_machine_t *, context), instruction,
                                remaining, next_pc, lh_bool_true);
}

lh_vm_result_t
lh_draw_machine_step_state(lh_ptr context, const lh_byte_t *instruction, lh_usize_t remaining,
                           lh_usize_t *next_pc)
{
    return lh_draw_machine_step(lh_cast_static(lh_draw_machine_t *, context), instruction,
                                remaining, next_pc, lh_bool_false);
}

lh_bool_t
lh_draw_machine_try_run_chunk(lh_draw_machine_t *self, lh_draw_reader_t *reader,
                              const lh_draw_chunk_header_t *header)
{
    const lh_bool_t draws = lh_math_rect_intersects(lh_draw_chunk_header_get_ink(header),
                                                    lh_draw_machine_get_damage(self));
    const lh_bool_t has_state = lh_cast_static(
        lh_bool_t,
        lh_math_ne(lh_bit_and(lh_draw_chunk_header_get_flags(header), LH_DRAW_CHUNK_FLAG_STATE),
                   0U));
    lh_return_ifn(draws || has_state, lh_bool_true);

    const lh_usize_t end = lh_draw_reader_get_chunk_end(reader);
    const lh_usize_t pc = lh_draw_reader_get_offset(reader);
    lh_return_if(pc > end, lh_bool_false);
    /* Every drawing instruction consumes at least one byte and never jumps,
       so remaining bytes are a sufficient instruction budget. */
    return lh_vm_run(lh_draw_reader_get_vm_mut(reader), end,
                     draws ? lh_draw_machine_step_draw : lh_draw_machine_step_state, self,
                     end - pc) == lh_vm_result_end;
}

lh_bool_t
lh_draw_machine_try_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                         const lh_math_rect_t *damage)
{
    return lh_draw_machine_try_play_with_resources(self, data, size, damage, lh_null, 0U, lh_null,
                                                   0U);
}

lh_bool_t
lh_draw_machine_try_play_with_images(lh_draw_machine_t *self, const lh_byte_t *data,
                                     lh_usize_t size, const lh_math_rect_t *damage,
                                     const lh_draw_image_t *images, lh_usize_t image_count)
{
    return lh_draw_machine_try_play_with_resources(self, data, size, damage, images, image_count,
                                                   lh_null, 0U);
}

lh_bool_t
lh_draw_machine_try_play_with_masks(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                                    const lh_math_rect_t *damage, const lh_draw_mask_t *masks,
                                    lh_usize_t mask_count)
{
    return lh_draw_machine_try_play_with_resources(self, data, size, damage, lh_null, 0U, masks,
                                                   mask_count);
}

lh_bool_t
lh_draw_machine_try_play_with_resources(lh_draw_machine_t *self, const lh_byte_t *data,
                                        lh_usize_t size, const lh_math_rect_t *damage,
                                        const lh_draw_image_t *images, lh_usize_t image_count,
                                        const lh_draw_mask_t *masks, lh_usize_t mask_count)
{
    const lh_draw_backend_t *backend = lh_draw_machine_get_backend(self);
    lh_return_ifn(lh_draw_backend_is_complete(backend), lh_bool_false);
    lh_draw_machine_set_damage(self, damage);
    lh_draw_machine_set_images(self, images);
    lh_draw_machine_set_image_count(self, image_count);
    lh_draw_machine_set_masks(self, masks);
    lh_draw_machine_set_mask_count(self, mask_count);
    lh_draw_state_init(lh_draw_machine_get_state_mut(self));

    lh_draw_backend_begin(backend, lh_draw_machine_get_context(self), damage);

    lh_draw_reader_t reader;
    lh_draw_reader_init(lh_addr_of(reader), data, size);
    lh_draw_chunk_header_t header;
    lh_bool_t whole = lh_bool_true;
    while (whole && lh_draw_reader_try_read_chunk(lh_addr_of(reader), lh_addr_of(header)))
    {
        whole = lh_draw_machine_try_run_chunk(self, lh_addr_of(reader), lh_addr_of(header));
    }
    whole = lh_cast_static(lh_bool_t, whole && lh_draw_reader_is_end(lh_addr_of(reader)));

    lh_draw_backend_end(backend, lh_draw_machine_get_context(self));
    return whole;
}

lh_void
lh_draw_machine_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                     const lh_math_rect_t *damage)
{
    lh_runtime_check_ifn(lh_draw_machine_try_play(self, data, size, damage),
                         lh_runtime_error_code_not_accepted);
}
