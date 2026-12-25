/**
 * @file command.c
 * @brief One drawing command and its bytes.
 */

#include <lh/core/draw/command.h>

#include <lh/core/bit/endian.h>
#include <lh/core/util/return.h>

/** Stored size of each kind, the kind byte included; `0` is not a command. */
static const lh_usize_t lh_draw_command_packed_sizes[LH_DRAW_COMMAND_KIND_COUNT] = {
    0U,                                 /* none */
    1U + LH_DRAW_RECT_PACKED_SIZE + 4U, /* fill_rect: rect, color */
    1U + LH_DRAW_POINT_PACKED_SIZE,     /* translate: offset */
    1U + LH_DRAW_RECT_PACKED_SIZE,      /* clip: rect */
    1U,                                 /* unclip */
    1U + LH_DRAW_RECT_PACKED_SIZE + 2U, /* blit: rect, image index */
    LH_DRAW_COMMAND_MAX_PACKED_SIZE,    /* blit_mask: rect, color, mask index */
    LH_DRAW_COMMAND_MAX_PACKED_SIZE,    /* fill_round: rect, color, radius */
    LH_DRAW_COMMAND_MAX_PACKED_SIZE     /* border: rect, color, thickness */
};

lh_draw_command_kind_t
lh_draw_command_get_kind(const lh_draw_command_t *self)
{
    lh_assert_runtime_ref(self);
    return self->kind;
}

lh_void
lh_draw_command_set_kind(lh_draw_command_t *self, lh_draw_command_kind_t kind)
{
    lh_assert_runtime_ref(self);
    self->kind = kind;
}

const lh_math_rect_t *
lh_draw_command_get_rect(const lh_draw_command_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

lh_math_rect_t *
lh_draw_command_get_rect_mut(lh_draw_command_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->rect);
}

const lh_math_point_t *
lh_draw_command_get_offset(const lh_draw_command_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->offset);
}

lh_math_point_t *
lh_draw_command_get_offset_mut(lh_draw_command_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->offset);
}

lh_u32_t
lh_draw_command_get_color(const lh_draw_command_t *self)
{
    lh_assert_runtime_ref(self);
    return self->color;
}

lh_void
lh_draw_command_set_color(lh_draw_command_t *self, lh_u32_t color)
{
    lh_assert_runtime_ref(self);
    self->color = color;
}

lh_u16_t
lh_draw_command_get_image_index(const lh_draw_command_t *self)
{
    lh_assert_runtime_ref(self);
    return self->image_index;
}

lh_void
lh_draw_command_set_image_index(lh_draw_command_t *self, lh_u16_t image_index)
{
    lh_assert_runtime_ref(self);
    self->image_index = image_index;
}

lh_u16_t
lh_draw_command_get_radius(const lh_draw_command_t *self)
{
    lh_assert_runtime_ref(self);
    return self->radius;
}

lh_void
lh_draw_command_set_radius(lh_draw_command_t *self, lh_u16_t radius)
{
    lh_assert_runtime_ref(self);
    self->radius = radius;
}

lh_usize_t
lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_t kind)
{
    lh_return_ifn(lh_math_lt(lh_cast_static(lh_usize_t, kind), LH_DRAW_COMMAND_KIND_COUNT), 0U);
    return lh_draw_command_packed_sizes[kind];
}

lh_usize_t
lh_draw_command_get_packed_size(const lh_draw_command_t *self)
{
    return lh_draw_command_get_packed_size_by_kind(lh_draw_command_get_kind(self));
}

lh_void
lh_draw_command_init_fill_rect(lh_draw_command_t *self, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_assert_runtime_ref(rect);
    lh_draw_command_set_kind(self, lh_draw_command_kind_fill_rect);
    *lh_draw_command_get_rect_mut(self) = *rect;
    lh_draw_command_set_color(self, color);
}

lh_void
lh_draw_command_init_blit(lh_draw_command_t *self, const lh_math_rect_t *rect, lh_u16_t image_index)
{
    lh_assert_runtime_ref(rect);
    lh_draw_command_set_kind(self, lh_draw_command_kind_blit);
    *lh_draw_command_get_rect_mut(self) = *rect;
    lh_draw_command_set_image_index(self, image_index);
}

lh_void
lh_draw_command_init_blit_mask(lh_draw_command_t *self, const lh_math_rect_t *rect, lh_u32_t color,
                               lh_u16_t mask_index)
{
    lh_assert_runtime_ref(rect);
    lh_draw_command_set_kind(self, lh_draw_command_kind_blit_mask);
    *lh_draw_command_get_rect_mut(self) = *rect;
    lh_draw_command_set_color(self, color);
    lh_draw_command_set_image_index(self, mask_index);
}

lh_void
lh_draw_command_init_fill_round(lh_draw_command_t *self, const lh_math_rect_t *rect,
                                lh_u16_t radius, lh_u32_t color)
{
    lh_assert_runtime_ref(rect);
    lh_draw_command_set_kind(self, lh_draw_command_kind_fill_round);
    *lh_draw_command_get_rect_mut(self) = *rect;
    lh_draw_command_set_radius(self, radius);
    lh_draw_command_set_color(self, color);
}

lh_void
lh_draw_command_init_border(lh_draw_command_t *self, const lh_math_rect_t *rect, lh_u16_t thickness,
                            lh_u32_t color)
{
    lh_assert_runtime_ref(rect);
    lh_draw_command_set_kind(self, lh_draw_command_kind_border);
    *lh_draw_command_get_rect_mut(self) = *rect;
    lh_draw_command_set_radius(self, thickness);
    lh_draw_command_set_color(self, color);
}

lh_void
lh_draw_command_init_translate(lh_draw_command_t *self, lh_math_scalar_t dx, lh_math_scalar_t dy)
{
    lh_draw_command_set_kind(self, lh_draw_command_kind_translate);
    lh_math_point_init(lh_draw_command_get_offset_mut(self), dx, dy);
}

lh_void
lh_draw_command_init_clip(lh_draw_command_t *self, const lh_math_rect_t *rect)
{
    lh_assert_runtime_ref(rect);
    lh_draw_command_set_kind(self, lh_draw_command_kind_clip);
    *lh_draw_command_get_rect_mut(self) = *rect;
}

lh_void
lh_draw_command_init_unclip(lh_draw_command_t *self)
{
    lh_draw_command_set_kind(self, lh_draw_command_kind_unclip);
}

lh_bool_t
lh_draw_command_is_state(const lh_draw_command_t *self)
{
    const lh_draw_command_kind_t kind = lh_draw_command_get_kind(self);
    return lh_math_eq(kind, lh_draw_command_kind_translate) ||
           lh_math_eq(kind, lh_draw_command_kind_clip) ||
           lh_math_eq(kind, lh_draw_command_kind_unclip);
}

lh_bool_t
lh_draw_command_is_packable(const lh_draw_command_t *self)
{
    switch (lh_draw_command_get_kind(self))
    {
    case lh_draw_command_kind_fill_rect:
    case lh_draw_command_kind_blit:
    case lh_draw_command_kind_blit_mask:
    case lh_draw_command_kind_fill_round:
    case lh_draw_command_kind_border:
    case lh_draw_command_kind_clip:
        return lh_draw_rect_is_packable(lh_draw_command_get_rect(self));
    case lh_draw_command_kind_translate:
        return lh_draw_point_is_packable(lh_draw_command_get_offset(self));
    case lh_draw_command_kind_unclip:
        return lh_bool_true;
    default:
        return lh_bool_false;
    }
}

lh_void
lh_draw_command_pack(const lh_draw_command_t *self, lh_byte_ptr out)
{
    lh_assert_runtime_ref(out);
    const lh_draw_command_kind_t kind = lh_draw_command_get_kind(self);
    lh_byte_ptr payload = lh_ptr_add_by_offset(lh_byte_t, out, 1U);
    switch (kind)
    {
    case lh_draw_command_kind_fill_rect:
        lh_draw_rect_pack(lh_draw_command_get_rect(self), payload);
        lh_bit_pack_le32(lh_draw_command_get_color(self),
                         lh_ptr_add_by_offset(lh_byte_t, payload, LH_DRAW_RECT_PACKED_SIZE));
        break;
    case lh_draw_command_kind_blit:
        lh_draw_rect_pack(lh_draw_command_get_rect(self), payload);
        lh_bit_pack_le16(lh_draw_command_get_image_index(self),
                         lh_ptr_add_by_offset(lh_byte_t, payload, LH_DRAW_RECT_PACKED_SIZE));
        break;
    case lh_draw_command_kind_blit_mask:
        lh_draw_rect_pack(lh_draw_command_get_rect(self), payload);
        lh_bit_pack_le32(lh_draw_command_get_color(self),
                         lh_ptr_add_by_offset(lh_byte_t, payload, LH_DRAW_RECT_PACKED_SIZE));
        lh_bit_pack_le16(lh_draw_command_get_image_index(self),
                         lh_ptr_add_by_offset(lh_byte_t, payload, LH_DRAW_RECT_PACKED_SIZE + 4U));
        break;
    case lh_draw_command_kind_fill_round:
    case lh_draw_command_kind_border:
        lh_draw_rect_pack(lh_draw_command_get_rect(self), payload);
        lh_bit_pack_le32(lh_draw_command_get_color(self),
                         lh_ptr_add_by_offset(lh_byte_t, payload, LH_DRAW_RECT_PACKED_SIZE));
        lh_bit_pack_le16(lh_draw_command_get_radius(self),
                         lh_ptr_add_by_offset(lh_byte_t, payload, LH_DRAW_RECT_PACKED_SIZE + 4U));
        break;
    case lh_draw_command_kind_clip:
        lh_draw_rect_pack(lh_draw_command_get_rect(self), payload);
        break;
    case lh_draw_command_kind_translate:
        lh_draw_point_pack(lh_draw_command_get_offset(self), payload);
        break;
    case lh_draw_command_kind_unclip:
        break;
    default:
        return;
    }
    out[0] = lh_cast_static(lh_byte_t, kind);
}

lh_usize_t
lh_draw_command_try_unpack_size(lh_draw_command_t *self, const lh_byte_ptr in, lh_usize_t size)
{
    lh_return_if(lh_math_eq(size, 0U), 0U);
    lh_assert_runtime_ref(in);

    const lh_draw_command_kind_t kind = lh_cast_static(lh_draw_command_kind_t, in[0]);
    const lh_usize_t need = lh_draw_command_get_packed_size_by_kind(kind);
    lh_return_if(lh_math_eq(need, 0U) || lh_math_gt(need, size), 0U);

    const lh_byte_ptr payload = lh_ptr_add_by_offset(const lh_byte_t, in, 1U);
    switch (kind)
    {
    case lh_draw_command_kind_fill_rect:
        lh_draw_rect_unpack(lh_draw_command_get_rect_mut(self), payload);
        lh_draw_command_set_color(self, lh_bit_unpack_le32(lh_ptr_add_by_offset(
                                            const lh_byte_t, payload, LH_DRAW_RECT_PACKED_SIZE)));
        break;
    case lh_draw_command_kind_blit:
        lh_draw_rect_unpack(lh_draw_command_get_rect_mut(self), payload);
        lh_draw_command_set_image_index(
            self, lh_bit_unpack_le16(
                      lh_ptr_add_by_offset(const lh_byte_t, payload, LH_DRAW_RECT_PACKED_SIZE)));
        break;
    case lh_draw_command_kind_blit_mask:
        lh_draw_rect_unpack(lh_draw_command_get_rect_mut(self), payload);
        lh_draw_command_set_color(self, lh_bit_unpack_le32(lh_ptr_add_by_offset(
                                            const lh_byte_t, payload, LH_DRAW_RECT_PACKED_SIZE)));
        lh_draw_command_set_image_index(
            self, lh_bit_unpack_le16(lh_ptr_add_by_offset(const lh_byte_t, payload,
                                                          LH_DRAW_RECT_PACKED_SIZE + 4U)));
        break;
    case lh_draw_command_kind_fill_round:
    case lh_draw_command_kind_border:
        lh_draw_rect_unpack(lh_draw_command_get_rect_mut(self), payload);
        lh_draw_command_set_color(self, lh_bit_unpack_le32(lh_ptr_add_by_offset(
                                            const lh_byte_t, payload, LH_DRAW_RECT_PACKED_SIZE)));
        lh_draw_command_set_radius(
            self, lh_bit_unpack_le16(lh_ptr_add_by_offset(const lh_byte_t, payload,
                                                          LH_DRAW_RECT_PACKED_SIZE + 4U)));
        break;
    case lh_draw_command_kind_clip:
        lh_draw_rect_unpack(lh_draw_command_get_rect_mut(self), payload);
        break;
    case lh_draw_command_kind_translate:
        lh_draw_point_unpack(lh_draw_command_get_offset_mut(self), payload);
        break;
    default:
        break;
    }
    lh_draw_command_set_kind(self, kind);
    return need;
}

lh_bool_t
lh_draw_command_try_unpack(lh_draw_command_t *self, const lh_byte_ptr in, lh_usize_t size)
{
    return lh_draw_command_try_unpack_size(self, in, size) != 0U;
}
