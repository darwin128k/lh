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
lh_draw_machine_init(lh_draw_machine_t *self, const lh_draw_backend_t *backend, lh_ptr context)
{
    lh_draw_machine_set_backend(self, backend);
    lh_draw_machine_set_context(self, context);
    lh_draw_state_init(lh_draw_machine_get_state_mut(self));
    lh_math_rect_init_empty(lh_draw_machine_get_damage_mut(self));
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
        lh_draw_backend_get_fill_rect(lh_draw_machine_get_backend(self))(
            lh_draw_machine_get_context(self), lh_addr_of(visible),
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

    lh_draw_command_t command;
    while (lh_draw_reader_try_read_command(reader, lh_addr_of(command)))
    {
        if (draws)
        {
            lh_return_ifn(lh_draw_machine_try_run_command(self, lh_addr_of(command)),
                          lh_bool_false);
        }
        else
        {
            lh_return_ifn(
                lh_draw_state_try_apply(lh_draw_machine_get_state_mut(self), lh_addr_of(command)),
                lh_bool_false);
        }
    }
    return lh_draw_reader_is_chunk_end(reader);
}

lh_bool_t
lh_draw_machine_try_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                         const lh_math_rect_t *damage)
{
    const lh_draw_backend_t *backend = lh_draw_machine_get_backend(self);
    lh_return_ifn(lh_draw_backend_is_complete(backend), lh_bool_false);
    lh_assert_runtime_ref(damage);
    *lh_draw_machine_get_damage_mut(self) = *damage;
    lh_draw_state_init(lh_draw_machine_get_state_mut(self));

    lh_draw_backend_begin_fn *begin = lh_draw_backend_get_begin(backend);
    if (lh_null_ne(lh_ptr_rcast(lh_void, begin)))
    {
        begin(lh_draw_machine_get_context(self), damage);
    }

    lh_draw_reader_t reader;
    lh_draw_reader_init(lh_addr_of(reader), data, size);
    lh_draw_chunk_header_t header;
    lh_bool_t whole = lh_bool_true;
    while (whole && lh_draw_reader_try_read_chunk(lh_addr_of(reader), lh_addr_of(header)))
    {
        whole = lh_draw_machine_try_run_chunk(self, lh_addr_of(reader), lh_addr_of(header));
    }
    whole = lh_cast_static(lh_bool_t, whole && lh_draw_reader_is_end(lh_addr_of(reader)));

    lh_draw_backend_end_fn *end = lh_draw_backend_get_end(backend);
    if (lh_null_ne(lh_ptr_rcast(lh_void, end)))
    {
        end(lh_draw_machine_get_context(self));
    }
    return whole;
}

lh_void
lh_draw_machine_play(lh_draw_machine_t *self, const lh_byte_t *data, lh_usize_t size,
                     const lh_math_rect_t *damage)
{
    lh_runtime_check_ifn(lh_draw_machine_try_play(self, data, size, damage),
                         lh_runtime_error_code_not_accepted);
}
