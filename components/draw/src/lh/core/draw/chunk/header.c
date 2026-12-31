/**
 * @file header.c
 * @brief The header in front of one chunk of commands.
 */

#include <lh/core/draw/chunk/header.h>

#include <lh/core/bit/endian.h>
#include <lh/core/util/return.h>

/** Offset of the ink in a stored header. */
#define LH_DRAW_CHUNK_HEADER_INK_OFFSET 2U
/** Offset of the flags in a stored header. */
#define LH_DRAW_CHUNK_HEADER_FLAGS_OFFSET                                                          \
    (LH_DRAW_CHUNK_HEADER_INK_OFFSET + LH_DRAW_RECT_PACKED_SIZE)
/** Offset of the reserved byte in a stored header. */
#define LH_DRAW_CHUNK_HEADER_RESERVED_OFFSET (LH_DRAW_CHUNK_HEADER_FLAGS_OFFSET + 1U)

lh_u16_t
lh_draw_chunk_header_get_size(const lh_draw_chunk_header_t *self)
{
    lh_assert_runtime_ref(self);
    return self->size;
}

lh_void
lh_draw_chunk_header_set_size(lh_draw_chunk_header_t *self, lh_u16_t size)
{
    lh_assert_runtime_ref(self);
    self->size = size;
}

const lh_math_rect_t *
lh_draw_chunk_header_get_ink(const lh_draw_chunk_header_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->ink);
}

lh_math_rect_t *
lh_draw_chunk_header_get_ink_mut(lh_draw_chunk_header_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->ink);
}

lh_draw_chunk_flags_t
lh_draw_chunk_header_get_flags(const lh_draw_chunk_header_t *self)
{
    lh_assert_runtime_ref(self);
    return self->flags;
}

lh_void
lh_draw_chunk_header_set_flags(lh_draw_chunk_header_t *self, lh_draw_chunk_flags_t flags)
{
    lh_assert_runtime_ref(self);
    self->flags = flags;
}

lh_void
lh_draw_chunk_header_init(lh_draw_chunk_header_t *self, lh_u16_t size, const lh_math_rect_t *ink,
                          lh_draw_chunk_flags_t flags)
{
    lh_assert_runtime_ref(ink);
    lh_draw_chunk_header_set_size(self, size);
    *lh_draw_chunk_header_get_ink_mut(self) = *ink;
    lh_draw_chunk_header_set_flags(self, flags);
}

lh_bool_t
lh_draw_chunk_header_is_packable(const lh_draw_chunk_header_t *self)
{
    return lh_draw_rect_is_packable(lh_draw_chunk_header_get_ink(self));
}

lh_void
lh_draw_chunk_header_pack(const lh_draw_chunk_header_t *self, lh_byte_ptr out)
{
    lh_bit_pack_le16(lh_draw_chunk_header_get_size(self), out);
    lh_draw_rect_pack(lh_draw_chunk_header_get_ink(self),
                      lh_ptr_add_by_offset(lh_byte_t, out, LH_DRAW_CHUNK_HEADER_INK_OFFSET));
    out[LH_DRAW_CHUNK_HEADER_FLAGS_OFFSET] = lh_draw_chunk_header_get_flags(self);
    out[LH_DRAW_CHUNK_HEADER_RESERVED_OFFSET] = 0U;
}

lh_bool_t
lh_draw_chunk_header_try_unpack(lh_draw_chunk_header_t *self, const lh_byte_ptr in)
{
    lh_assert_runtime_ref(in);
    lh_return_ifn(lh_math_eq(in[LH_DRAW_CHUNK_HEADER_RESERVED_OFFSET], 0U), lh_bool_false);
    lh_draw_chunk_header_set_size(self, lh_bit_unpack_le16(in));
    lh_draw_rect_unpack(lh_draw_chunk_header_get_ink_mut(self),
                        lh_ptr_add_by_offset(const lh_byte_t, in, LH_DRAW_CHUNK_HEADER_INK_OFFSET));
    lh_draw_chunk_header_set_flags(self, in[LH_DRAW_CHUNK_HEADER_FLAGS_OFFSET]);
    return lh_bool_true;
}
