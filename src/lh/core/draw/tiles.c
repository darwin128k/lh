/**
 * @file tiles.c
 * @brief A buffer of 4-bit tiles, and the rasterizer into it.
 */

#include <lh/core/draw/tiles.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/memory.h>
#include <lh/core/util/return.h>

const lh_byte_t *
lh_draw_tiles_get_data(const lh_draw_tiles_t *self)
{
    lh_assert_runtime_ref(self);
    return self->data;
}

lh_byte_t *
lh_draw_tiles_get_data_mut(lh_draw_tiles_t *self)
{
    lh_assert_runtime_ref(self);
    return self->data;
}

lh_void
lh_draw_tiles_set_data(lh_draw_tiles_t *self, lh_byte_t *data)
{
    lh_assert_runtime_ref(self);
    self->data = data;
}

const lh_math_rect_t *
lh_draw_tiles_get_area(const lh_draw_tiles_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->area);
}

lh_math_rect_t *
lh_draw_tiles_get_area_mut(lh_draw_tiles_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->area);
}

const lh_draw_palette_t *
lh_draw_tiles_get_palette(const lh_draw_tiles_t *self)
{
    lh_assert_runtime_ref(self);
    return self->palette;
}

lh_void
lh_draw_tiles_set_palette(lh_draw_tiles_t *self, const lh_draw_palette_t *palette)
{
    lh_assert_runtime_ref(self);
    self->palette = palette;
}

lh_void
lh_draw_tiles_round_out(const lh_math_rect_t *rect, lh_math_rect_t *out)
{
    if (lh_math_rect_is_empty(rect))
    {
        lh_math_rect_init_empty(out);
        return;
    }
    const lh_math_scalar_t grid = lh_bit_not(LH_DRAW_TILES_TILE_SIZE - 1);
    const lh_math_scalar_t left = lh_bit_and(lh_math_rect_get_x(rect), grid);
    const lh_math_scalar_t top = lh_bit_and(lh_math_rect_get_y(rect), grid);
    const lh_math_scalar_t right = lh_bit_and(
        lh_math_rect_get_x(rect) + lh_math_rect_get_width(rect) + LH_DRAW_TILES_TILE_SIZE - 1,
        grid);
    const lh_math_scalar_t bottom = lh_bit_and(
        lh_math_rect_get_y(rect) + lh_math_rect_get_height(rect) + LH_DRAW_TILES_TILE_SIZE - 1,
        grid);
    lh_math_rect_init(out, left, top, right - left, bottom - top);
}

lh_byte_t
lh_draw_tiles_get_pair(lh_u8_t index)
{
    return lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_shl(index, 4), index));
}

lh_void
lh_draw_tiles_init(lh_draw_tiles_t *self, lh_byte_t *data, const lh_math_rect_t *area,
                   const lh_draw_palette_t *palette)
{
    lh_assert_runtime_ref(area);
    lh_draw_tiles_set_data(self, data);
    *lh_draw_tiles_get_area_mut(self) = *area;
    lh_draw_tiles_set_palette(self, palette);
}

lh_bool_t
lh_draw_tiles_is_high_nibble(const lh_draw_tiles_t *self, lh_math_scalar_t x)
{
    /* The area is on the tile grid, so an even local x starts a byte. */
    return lh_math_is_zero((x - lh_math_rect_get_x(lh_draw_tiles_get_area(self))) % 2);
}

lh_usize_t
lh_draw_tiles_get_columns(const lh_draw_tiles_t *self)
{
    return lh_cast_static(lh_usize_t, lh_math_rect_get_width(lh_draw_tiles_get_area(self)) /
                                          LH_DRAW_TILES_TILE_SIZE);
}

lh_usize_t
lh_draw_tiles_get_size_of_bytes(const lh_draw_tiles_t *self)
{
    const lh_usize_t rows =
        lh_cast_static(lh_usize_t, lh_math_rect_get_height(lh_draw_tiles_get_area(self)) /
                                       LH_DRAW_TILES_TILE_SIZE);
    return lh_draw_tiles_get_columns(self) * rows * LH_DRAW_TILES_TILE_PACKED_SIZE;
}

lh_usize_t
lh_draw_tiles_get_tile_offset(const lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y)
{
    const lh_math_rect_t *area = lh_draw_tiles_get_area(self);
    const lh_usize_t column =
        lh_cast_static(lh_usize_t, (x - lh_math_rect_get_x(area)) / LH_DRAW_TILES_TILE_SIZE);
    const lh_usize_t row =
        lh_cast_static(lh_usize_t, (y - lh_math_rect_get_y(area)) / LH_DRAW_TILES_TILE_SIZE);
    return (row * lh_draw_tiles_get_columns(self) + column) * LH_DRAW_TILES_TILE_PACKED_SIZE;
}

lh_usize_t
lh_draw_tiles_get_offset(const lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y)
{
    const lh_math_rect_t *area = lh_draw_tiles_get_area(self);
    const lh_usize_t row_in_tile =
        lh_cast_static(lh_usize_t, (y - lh_math_rect_get_y(area)) % LH_DRAW_TILES_TILE_SIZE);
    const lh_usize_t column_in_tile =
        lh_cast_static(lh_usize_t, (x - lh_math_rect_get_x(area)) % LH_DRAW_TILES_TILE_SIZE);
    return lh_draw_tiles_get_tile_offset(self, x, y) + row_in_tile * LH_DRAW_TILES_ROW_PACKED_SIZE +
           column_in_tile / 2U;
}

const lh_byte_t *
lh_draw_tiles_get_tile(const lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y)
{
    return lh_ptr_add_by_offset(const lh_byte_t, lh_draw_tiles_get_data(self),
                                lh_draw_tiles_get_tile_offset(self, x, y));
}

lh_void
lh_draw_tiles_clear(lh_draw_tiles_t *self, lh_u8_t index)
{
    lh_memory_set(lh_draw_tiles_get_data_mut(self), lh_draw_tiles_get_size_of_bytes(self),
                  lh_draw_tiles_get_pair(index));
}

lh_u8_t
lh_draw_tiles_get_index(const lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y)
{
    const lh_byte_t pair = lh_draw_tiles_get_data(self)[lh_draw_tiles_get_offset(self, x, y)];
    return lh_cast_static(lh_u8_t, lh_draw_tiles_is_high_nibble(self, x) ? lh_bit_shr(pair, 4)
                                                                         : lh_bit_and(pair, 0x0FU));
}

lh_void
lh_draw_tiles_set_index(lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y,
                        lh_u8_t index)
{
    lh_byte_t *pair = lh_ptr_add_by_offset(lh_byte_t, lh_draw_tiles_get_data_mut(self),
                                           lh_draw_tiles_get_offset(self, x, y));
    *pair =
        lh_draw_tiles_is_high_nibble(self, x)
            ? lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_and(*pair, 0x0FU), lh_bit_shl(index, 4)))
            : lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_and(*pair, 0xF0U), index));
}

lh_void
lh_draw_tiles_fill_span(lh_draw_tiles_t *self, lh_math_scalar_t x, lh_math_scalar_t y,
                        lh_math_scalar_t width, lh_u8_t index)
{
    const lh_math_scalar_t end = x + width;
    lh_math_scalar_t at = x;
    while (at < end)
    {
        if (lh_draw_tiles_is_high_nibble(self, at) && at + 1 < end)
        {
            lh_draw_tiles_get_data_mut(self)[lh_draw_tiles_get_offset(self, at, y)] =
                lh_draw_tiles_get_pair(index);
            at += 2;
        }
        else
        {
            lh_draw_tiles_set_index(self, at, y, index);
            ++at;
        }
    }
}

lh_void
lh_draw_tiles_fill_rect(lh_draw_tiles_t *self, const lh_math_rect_t *rect, lh_u8_t index)
{
    lh_math_rect_t cut;
    lh_return_ifn(
        lh_math_rect_try_get_intersection(rect, lh_draw_tiles_get_area(self), lh_addr_of(cut)));
    const lh_math_scalar_t x = lh_math_rect_get_x(lh_addr_of(cut));
    const lh_math_scalar_t width = lh_math_rect_get_width(lh_addr_of(cut));
    const lh_math_scalar_t top = lh_math_rect_get_y(lh_addr_of(cut));
    const lh_math_scalar_t bottom = top + lh_math_rect_get_height(lh_addr_of(cut));
    for (lh_math_scalar_t y = top; y < bottom; ++y)
    {
        lh_draw_tiles_fill_span(self, x, y, width, index);
    }
}

lh_void
lh_draw_tiles_fill_rect_color(lh_draw_tiles_t *self, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_return_if(lh_math_lt(lh_draw_color_get_alpha(color), LH_DRAW_TILES_ALPHA_THRESHOLD));
    const lh_usize_t index = lh_draw_palette_find_nearest(lh_draw_tiles_get_palette(self), color);
    lh_draw_tiles_fill_rect(self, rect, lh_cast_static(lh_u8_t, index));
}
