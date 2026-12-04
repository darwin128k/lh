/**
 * @file tiles.c
 * @brief A buffer of 4-bit tiles in the VDP's layout, and filling it.
 */

#include <lh/os/system/megadrive/tiles.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/memory.h>
#include <lh/core/util/return.h>

const lh_byte_t *
lh_os_system_megadrive_tiles_get_data(const lh_os_system_megadrive_tiles_t *self)
{
    lh_assert_runtime_ref(self);
    return self->data;
}

lh_byte_t *
lh_os_system_megadrive_tiles_get_data_mut(lh_os_system_megadrive_tiles_t *self)
{
    lh_assert_runtime_ref(self);
    return self->data;
}

lh_void
lh_os_system_megadrive_tiles_set_data(lh_os_system_megadrive_tiles_t *self, lh_byte_t *data)
{
    lh_assert_runtime_ref(self);
    self->data = data;
}

const lh_math_rect_t *
lh_os_system_megadrive_tiles_get_area(const lh_os_system_megadrive_tiles_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->area);
}

lh_math_rect_t *
lh_os_system_megadrive_tiles_get_area_mut(lh_os_system_megadrive_tiles_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->area);
}

lh_byte_t
lh_os_system_megadrive_tiles_get_pair(lh_u8_t index)
{
    return lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_shl(index, 4), index));
}

lh_usize_t
lh_os_system_megadrive_tiles_get_line_offset(lh_usize_t x)
{
    return lh_bit_or(lh_bit_shl(lh_bit_shr(x, 3), 5), lh_bit_shr(lh_bit_and(x, 7U), 1));
}

lh_usize_t
lh_os_system_megadrive_tiles_get_line_step(lh_usize_t row_size, lh_usize_t next)
{
    /* Inside a tile the next row is 4 bytes on; from a tile's last row the
       next row of tiles starts a whole row of tiles on, less the 7 rows
       already stepped. */
    return lh_math_is_zero(lh_bit_and(next, 7U))
               ? row_size - 7U * LH_OS_SYSTEM_MEGADRIVE_TILES_ROW_PACKED_SIZE
               : LH_OS_SYSTEM_MEGADRIVE_TILES_ROW_PACKED_SIZE;
}

lh_void
lh_os_system_megadrive_tiles_init(lh_os_system_megadrive_tiles_t *self, lh_byte_t *data,
                                  const lh_math_rect_t *area)
{
    lh_assert_runtime_ref(area);
    lh_os_system_megadrive_tiles_set_data(self, data);
    *lh_os_system_megadrive_tiles_get_area_mut(self) = *area;
}

lh_bool_t
lh_os_system_megadrive_tiles_is_high_nibble(const lh_os_system_megadrive_tiles_t *self,
                                            lh_math_scalar_t x)
{
    /* The area is on the tile grid, so an even local x starts a byte. */
    return lh_math_is_zero((x - lh_math_rect_get_x(lh_os_system_megadrive_tiles_get_area(self))) %
                           2);
}

lh_usize_t
lh_os_system_megadrive_tiles_get_columns(const lh_os_system_megadrive_tiles_t *self)
{
    return lh_cast_static(lh_usize_t,
                          lh_math_rect_get_width(lh_os_system_megadrive_tiles_get_area(self)) /
                              LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE);
}

lh_usize_t
lh_os_system_megadrive_tiles_get_rows(const lh_os_system_megadrive_tiles_t *self)
{
    return lh_cast_static(lh_usize_t,
                          lh_math_rect_get_height(lh_os_system_megadrive_tiles_get_area(self)) /
                              LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE);
}

lh_void
lh_os_system_megadrive_tiles_fill_line(lh_byte_t *line, lh_usize_t begin, lh_usize_t end,
                                       lh_u8_t index)
{
    const lh_byte_t pair = lh_os_system_megadrive_tiles_get_pair(index);
    lh_usize_t x = begin;
    if (x < end && lh_bit_and(x, 1U))
    {
        lh_byte_t *at =
            lh_ptr_add_by_offset(lh_byte_t, line, lh_os_system_megadrive_tiles_get_line_offset(x));
        *at = lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_and(*at, 0xF0U), index));
        ++x;
    }
    /* Pairs up to the next tile's edge. */
    while (x + 1U < end && lh_bit_and(x, 7U))
    {
        *lh_ptr_add_by_offset(lh_byte_t, line, lh_os_system_megadrive_tiles_get_line_offset(x)) =
            pair;
        x += 2U;
    }
    /* Whole rows of tiles: 4 bytes in one long write, the next tile 32 bytes
       on. The long is made once, by shifts: the 68000 has no 32-bit multiply. */
    const lh_u16_t half = lh_cast_static(lh_u16_t, lh_bit_or(lh_bit_shl(pair, 8), pair));
    const lh_u32_t word = lh_bit_or(lh_bit_shl(lh_cast_static(lh_u32_t, half), 16), half);
    lh_u32_t *at =
        lh_ptr_add_by_offset(lh_u32_t, line, lh_os_system_megadrive_tiles_get_line_offset(x));
    while (x + 8U <= end)
    {
        *at = word;
        at = lh_ptr_add_by_offset(lh_u32_t, at, LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE);
        x += 8U;
    }
    while (x + 1U < end)
    {
        *lh_ptr_add_by_offset(lh_byte_t, line, lh_os_system_megadrive_tiles_get_line_offset(x)) =
            pair;
        x += 2U;
    }
    if (x < end)
    {
        lh_byte_t *last =
            lh_ptr_add_by_offset(lh_byte_t, line, lh_os_system_megadrive_tiles_get_line_offset(x));
        *last =
            lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_and(*last, 0x0FU), lh_bit_shl(index, 4)));
    }
}

lh_usize_t
lh_os_system_megadrive_tiles_get_row_size_of_bytes(const lh_os_system_megadrive_tiles_t *self)
{
    return lh_os_system_megadrive_tiles_get_columns(self) *
           LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE;
}

lh_usize_t
lh_os_system_megadrive_tiles_get_size_of_bytes(const lh_os_system_megadrive_tiles_t *self)
{
    return lh_os_system_megadrive_tiles_get_row_size_of_bytes(self) *
           lh_os_system_megadrive_tiles_get_rows(self);
}

lh_usize_t
lh_os_system_megadrive_tiles_get_tile_offset(const lh_os_system_megadrive_tiles_t *self,
                                             lh_math_scalar_t x, lh_math_scalar_t y)
{
    const lh_math_rect_t *area = lh_os_system_megadrive_tiles_get_area(self);
    const lh_usize_t column = lh_cast_static(
        lh_usize_t, (x - lh_math_rect_get_x(area)) / LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE);
    const lh_usize_t row = lh_cast_static(lh_usize_t, (y - lh_math_rect_get_y(area)) /
                                                          LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE);
    return row * lh_os_system_megadrive_tiles_get_row_size_of_bytes(self) +
           column * LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE;
}

const lh_byte_t *
lh_os_system_megadrive_tiles_get_row(const lh_os_system_megadrive_tiles_t *self, lh_usize_t row)
{
    return lh_ptr_add_by_offset(const lh_byte_t, lh_os_system_megadrive_tiles_get_data(self),
                                row *lh_os_system_megadrive_tiles_get_row_size_of_bytes(self));
}

lh_byte_t *
lh_os_system_megadrive_tiles_get_line_mut(lh_os_system_megadrive_tiles_t *self, lh_math_scalar_t y)
{
    const lh_usize_t local = lh_cast_static(
        lh_usize_t, y - lh_math_rect_get_y(lh_os_system_megadrive_tiles_get_area(self)));
    return lh_ptr_add_by_offset(
        lh_byte_t, lh_os_system_megadrive_tiles_get_data_mut(self),
        lh_bit_shr(local, 3) * lh_os_system_megadrive_tiles_get_row_size_of_bytes(self) +
            lh_bit_and(local, 7U) * LH_OS_SYSTEM_MEGADRIVE_TILES_ROW_PACKED_SIZE);
}

lh_usize_t
lh_os_system_megadrive_tiles_get_offset(const lh_os_system_megadrive_tiles_t *self,
                                        lh_math_scalar_t x, lh_math_scalar_t y)
{
    const lh_math_rect_t *area = lh_os_system_megadrive_tiles_get_area(self);
    const lh_usize_t row_in_tile = lh_cast_static(
        lh_usize_t, (y - lh_math_rect_get_y(area)) % LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE);
    const lh_usize_t column_in_tile = lh_cast_static(
        lh_usize_t, (x - lh_math_rect_get_x(area)) % LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE);
    return lh_os_system_megadrive_tiles_get_tile_offset(self, x, y) +
           row_in_tile * LH_OS_SYSTEM_MEGADRIVE_TILES_ROW_PACKED_SIZE + column_in_tile / 2U;
}

const lh_byte_t *
lh_os_system_megadrive_tiles_get_tile(const lh_os_system_megadrive_tiles_t *self,
                                      lh_math_scalar_t x, lh_math_scalar_t y)
{
    return lh_ptr_add_by_offset(const lh_byte_t, lh_os_system_megadrive_tiles_get_data(self),
                                lh_os_system_megadrive_tiles_get_tile_offset(self, x, y));
}

lh_void
lh_os_system_megadrive_tiles_clear(lh_os_system_megadrive_tiles_t *self, lh_u8_t index)
{
    lh_memory_set(lh_os_system_megadrive_tiles_get_data_mut(self),
                  lh_os_system_megadrive_tiles_get_size_of_bytes(self),
                  lh_os_system_megadrive_tiles_get_pair(index));
}

lh_void
lh_os_system_megadrive_tiles_fill_span(lh_os_system_megadrive_tiles_t *self, lh_math_scalar_t x,
                                       lh_math_scalar_t y, lh_math_scalar_t width, lh_u8_t index)
{
    const lh_usize_t begin = lh_cast_static(
        lh_usize_t, x - lh_math_rect_get_x(lh_os_system_megadrive_tiles_get_area(self)));
    lh_os_system_megadrive_tiles_fill_line(lh_os_system_megadrive_tiles_get_line_mut(self, y),
                                           begin, begin + lh_cast_static(lh_usize_t, width), index);
}

lh_void
lh_os_system_megadrive_tiles_fill_rect(lh_os_system_megadrive_tiles_t *self,
                                       const lh_math_rect_t *rect, lh_u8_t index)
{
    lh_math_rect_t cut;
    lh_return_ifn(lh_math_rect_try_get_intersection(
        rect, lh_os_system_megadrive_tiles_get_area(self), lh_addr_of(cut)));
    const lh_math_scalar_t x = lh_math_rect_get_x(lh_addr_of(cut));
    const lh_math_scalar_t width = lh_math_rect_get_width(lh_addr_of(cut));
    const lh_math_scalar_t top = lh_math_rect_get_y(lh_addr_of(cut));
    const lh_math_scalar_t bottom = top + lh_math_rect_get_height(lh_addr_of(cut));
    const lh_usize_t begin = lh_cast_static(
        lh_usize_t, x - lh_math_rect_get_x(lh_os_system_megadrive_tiles_get_area(self)));
    const lh_usize_t end = begin + lh_cast_static(lh_usize_t, width);
    const lh_usize_t row_size = lh_os_system_megadrive_tiles_get_row_size_of_bytes(self);
    lh_usize_t local = lh_cast_static(
        lh_usize_t, top - lh_math_rect_get_y(lh_os_system_megadrive_tiles_get_area(self)));
    lh_byte_t *line = lh_os_system_megadrive_tiles_get_line_mut(self, top);
    for (lh_math_scalar_t y = top; y < bottom; ++y)
    {
        lh_os_system_megadrive_tiles_fill_line(line, begin, end, index);
        ++local;
        line = lh_ptr_add_by_offset(lh_byte_t, line,
                                    lh_os_system_megadrive_tiles_get_line_step(row_size, local));
    }
}

lh_u8_t
lh_os_system_megadrive_tiles_get_index(const lh_os_system_megadrive_tiles_t *self,
                                       lh_math_scalar_t x, lh_math_scalar_t y)
{
    const lh_byte_t pair = lh_os_system_megadrive_tiles_get_data(
        self)[lh_os_system_megadrive_tiles_get_offset(self, x, y)];
    return lh_cast_static(lh_u8_t, lh_os_system_megadrive_tiles_is_high_nibble(self, x)
                                       ? lh_bit_shr(pair, 4)
                                       : lh_bit_and(pair, 0x0FU));
}

lh_void
lh_os_system_megadrive_tiles_set_index(lh_os_system_megadrive_tiles_t *self, lh_math_scalar_t x,
                                       lh_math_scalar_t y, lh_u8_t index)
{
    lh_byte_t *pair =
        lh_ptr_add_by_offset(lh_byte_t, lh_os_system_megadrive_tiles_get_data_mut(self),
                             lh_os_system_megadrive_tiles_get_offset(self, x, y));
    *pair =
        lh_os_system_megadrive_tiles_is_high_nibble(self, x)
            ? lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_and(*pair, 0x0FU), lh_bit_shl(index, 4)))
            : lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_and(*pair, 0xF0U), index));
}
