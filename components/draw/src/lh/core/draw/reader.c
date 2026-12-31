/**
 * @file reader.c
 * @brief Walk a stored display list.
 */

#include <lh/core/draw/reader.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_vm_t *
lh_draw_reader_get_vm(const lh_draw_reader_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->vm);
}

lh_vm_t *
lh_draw_reader_get_vm_mut(lh_draw_reader_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->vm);
}

const lh_byte_t *
lh_draw_reader_get_data(const lh_draw_reader_t *self)
{
    return lh_vm_get_data(lh_draw_reader_get_vm(self));
}

lh_void
lh_draw_reader_set_data(lh_draw_reader_t *self, const lh_byte_t *data)
{
    lh_vm_set_data(lh_draw_reader_get_vm_mut(self), data);
}

lh_usize_t
lh_draw_reader_get_size(const lh_draw_reader_t *self)
{
    return lh_vm_get_size(lh_draw_reader_get_vm(self));
}

lh_void
lh_draw_reader_set_size(lh_draw_reader_t *self, lh_usize_t size)
{
    lh_vm_set_size(lh_draw_reader_get_vm_mut(self), size);
}

lh_usize_t
lh_draw_reader_get_offset(const lh_draw_reader_t *self)
{
    return lh_vm_get_pc(lh_draw_reader_get_vm(self));
}

lh_void
lh_draw_reader_set_offset(lh_draw_reader_t *self, lh_usize_t offset)
{
    lh_vm_set_pc(lh_draw_reader_get_vm_mut(self), offset);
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
    lh_vm_init(lh_draw_reader_get_vm_mut(self), data, size);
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
    const lh_usize_t end = lh_draw_reader_get_size(self);
    const lh_byte_t *data;
    lh_return_ifn(lh_vm_try_get_range(lh_draw_reader_get_vm(self), begin, end, &data),
                  lh_bool_false);
    const lh_usize_t left = end - begin;
    lh_return_if(lh_math_lt(left, LH_DRAW_CHUNK_HEADER_PACKED_SIZE), lh_bool_false);

    lh_draw_chunk_header_t read;
    lh_return_ifn(lh_draw_chunk_header_try_unpack(lh_addr_of(read), data), lh_bool_false);
    const lh_usize_t size = lh_draw_chunk_header_get_size(lh_addr_of(read));
    lh_return_if(lh_math_gt(size, left - LH_DRAW_CHUNK_HEADER_PACKED_SIZE), lh_bool_false);

    const lh_usize_t commands = begin + LH_DRAW_CHUNK_HEADER_PACKED_SIZE;
    lh_return_ifn(lh_vm_try_seek(lh_draw_reader_get_vm_mut(self), commands), lh_bool_false);
    lh_draw_reader_set_chunk_end(self, commands + size);
    *header = read;
    return lh_bool_true;
}

lh_bool_t
lh_draw_reader_try_read_command(lh_draw_reader_t *self, lh_draw_command_t *command)
{
    const lh_usize_t offset = lh_draw_reader_get_offset(self);
    const lh_usize_t end = lh_draw_reader_get_chunk_end(self);
    const lh_byte_t *data;
    lh_return_ifn(lh_vm_try_get_range(lh_draw_reader_get_vm(self), offset, end, &data),
                  lh_bool_false);
    const lh_usize_t consumed = lh_draw_command_try_unpack_size(command, data, end - offset);
    lh_return_if(consumed == 0U, lh_bool_false);
    lh_draw_reader_set_offset(self, offset + consumed);
    return lh_bool_true;
}
