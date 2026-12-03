/**
 * @file reader.c
 * @brief Walk a stored display list.
 */

#include <lh/core/draw/reader.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_byte_t *
lh_draw_reader_get_data(const lh_draw_reader_t *self)
{
    lh_assert_runtime_ref(self);
    return self->data;
}

lh_void
lh_draw_reader_set_data(lh_draw_reader_t *self, const lh_byte_t *data)
{
    lh_assert_runtime_ref(self);
    self->data = data;
}

lh_usize_t
lh_draw_reader_get_size(const lh_draw_reader_t *self)
{
    lh_assert_runtime_ref(self);
    return self->size;
}

lh_void
lh_draw_reader_set_size(lh_draw_reader_t *self, lh_usize_t size)
{
    lh_assert_runtime_ref(self);
    self->size = size;
}

lh_usize_t
lh_draw_reader_get_offset(const lh_draw_reader_t *self)
{
    lh_assert_runtime_ref(self);
    return self->offset;
}

lh_void
lh_draw_reader_set_offset(lh_draw_reader_t *self, lh_usize_t offset)
{
    lh_assert_runtime_ref(self);
    self->offset = offset;
}

lh_usize_t
lh_draw_reader_get_chunk_end(const lh_draw_reader_t *self)
{
    lh_assert_runtime_ref(self);
    return self->chunk_end;
}

lh_void
lh_draw_reader_set_chunk_end(lh_draw_reader_t *self, lh_usize_t chunk_end)
{
    lh_assert_runtime_ref(self);
    self->chunk_end = chunk_end;
}

lh_void
lh_draw_reader_init(lh_draw_reader_t *self, const lh_byte_t *data, lh_usize_t size)
{
    lh_draw_reader_set_data(self, data);
    lh_draw_reader_set_size(self, size);
    lh_draw_reader_set_offset(self, 0U);
    lh_draw_reader_set_chunk_end(self, 0U);
}

lh_bool_t
lh_draw_reader_is_end(const lh_draw_reader_t *self)
{
    return lh_math_ge(lh_draw_reader_get_chunk_end(self), lh_draw_reader_get_size(self));
}

lh_bool_t
lh_draw_reader_is_chunk_end(const lh_draw_reader_t *self)
{
    return lh_math_eq(lh_draw_reader_get_offset(self), lh_draw_reader_get_chunk_end(self));
}

lh_bool_t
lh_draw_reader_try_read_chunk(lh_draw_reader_t *self, lh_draw_chunk_header_t *header)
{
    const lh_usize_t begin = lh_draw_reader_get_chunk_end(self);
    const lh_usize_t left = lh_draw_reader_get_size(self) - begin;
    lh_return_if(lh_math_lt(left, LH_DRAW_CHUNK_HEADER_PACKED_SIZE), lh_bool_false);

    lh_draw_chunk_header_t read;
    lh_return_ifn(lh_draw_chunk_header_try_unpack(
                      lh_addr_of(read),
                      lh_ptr_add_by_offset(const lh_byte_t, lh_draw_reader_get_data(self), begin)),
                  lh_bool_false);
    const lh_usize_t size = lh_draw_chunk_header_get_size(lh_addr_of(read));
    lh_return_if(lh_math_gt(size, left - LH_DRAW_CHUNK_HEADER_PACKED_SIZE), lh_bool_false);

    const lh_usize_t commands = begin + LH_DRAW_CHUNK_HEADER_PACKED_SIZE;
    lh_draw_reader_set_offset(self, commands);
    lh_draw_reader_set_chunk_end(self, commands + size);
    *header = read;
    return lh_bool_true;
}

lh_bool_t
lh_draw_reader_try_read_command(lh_draw_reader_t *self, lh_draw_command_t *command)
{
    const lh_usize_t offset = lh_draw_reader_get_offset(self);
    lh_return_ifn(lh_draw_command_try_unpack(
                      command,
                      lh_ptr_add_by_offset(const lh_byte_t, lh_draw_reader_get_data(self), offset),
                      lh_draw_reader_get_chunk_end(self) - offset),
                  lh_bool_false);
    lh_draw_reader_set_offset(self, offset + lh_draw_command_get_packed_size(command));
    return lh_bool_true;
}
