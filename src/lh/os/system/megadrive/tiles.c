/**
 * @file tiles.c
 * @brief A buffer of 4-bit tiles in the VDP's layout, by columns or by rows,
 *        and filling it.
 */

#include <lh/os/system/megadrive/tiles.h>

#include <lh/core/bit/endian.h>
#include <lh/core/memory.h>
#include <lh/core/numeric/mul.h>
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

lh_os_system_megadrive_tiles_order_t
lh_os_system_megadrive_tiles_get_order(const lh_os_system_megadrive_tiles_t *self)
{
    lh_assert_runtime_ref(self);
    return self->order;
}

lh_void
lh_os_system_megadrive_tiles_set_order(lh_os_system_megadrive_tiles_t *self,
                                       lh_os_system_megadrive_tiles_order_t order)
{
    lh_assert_runtime_ref(self);
    self->order = order;
}

lh_byte_t
lh_os_system_megadrive_tiles_get_pair(lh_u8_t index)
{
    return lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_shl(index, 4), index));
}

lh_u32_t
lh_os_system_megadrive_tiles_get_mask(lh_usize_t begin, lh_usize_t end)
{
    /* Pixel 0 in the top nibble; the pixels from end on cleared (none when
       end is 8, where a shift by 32 would be undefined). */
    const lh_u32_t from = lh_bit_shr(0xFFFFFFFFUL, begin * 4U);
    const lh_u32_t after = lh_math_lt(end, 8U) ? lh_bit_shr(0xFFFFFFFFUL, end * 4U) : 0U;
    const lh_u32_t mask = lh_bit_and(from, lh_bit_not(after));
#if LH_BIT_BIG_ENDIAN
    return mask;
#else
    return lh_bit_bswap_u32(mask);
#endif
}

lh_void
lh_os_system_megadrive_tiles_fill_column(lh_u32_t *at, lh_usize_t count, lh_u32_t word,
                                         lh_u32_t mask)
{
    if (lh_math_eq(mask, 0xFFFFFFFFUL))
    {
        for (lh_usize_t i = 0U; i < count; ++i)
        {
            at[i] = word;
        }
        return;
    }
    const lh_u32_t ink = lh_bit_and(word, mask);
    const lh_u32_t keep = lh_bit_not(mask);
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        at[i] = lh_bit_or(lh_bit_and(at[i], keep), ink);
    }
}

lh_u32_t
lh_os_system_megadrive_tiles_get_word(lh_u8_t index)
{
    const lh_byte_t pair = lh_os_system_megadrive_tiles_get_pair(index);
    const lh_u32_t half = lh_bit_or(lh_bit_shl(lh_cast_static(lh_u32_t, pair), 8), pair);
    return lh_bit_or(lh_bit_shl(half, 16), half);
}

lh_void
lh_os_system_megadrive_tiles_init(lh_os_system_megadrive_tiles_t *self, lh_byte_t *data,
                                  const lh_math_rect_t *area,
                                  lh_os_system_megadrive_tiles_order_t order)
{
    lh_assert_runtime_ref(area);
    lh_os_system_megadrive_tiles_set_data(self, data);
    *lh_os_system_megadrive_tiles_get_area_mut(self) = *area;
    lh_os_system_megadrive_tiles_set_order(self, order);
}

lh_bool_t
lh_os_system_megadrive_tiles_is_by_columns(const lh_os_system_megadrive_tiles_t *self)
{
    return lh_math_eq(lh_os_system_megadrive_tiles_get_order(self),
                      lh_os_system_megadrive_tiles_order_columns);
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

lh_usize_t
lh_os_system_megadrive_tiles_get_lines(const lh_os_system_megadrive_tiles_t *self)
{
    return lh_os_system_megadrive_tiles_is_by_columns(self)
               ? lh_os_system_megadrive_tiles_get_columns(self)
               : lh_os_system_megadrive_tiles_get_rows(self);
}

lh_usize_t
lh_os_system_megadrive_tiles_get_line_tiles(const lh_os_system_megadrive_tiles_t *self)
{
    return lh_os_system_megadrive_tiles_is_by_columns(self)
               ? lh_os_system_megadrive_tiles_get_rows(self)
               : lh_os_system_megadrive_tiles_get_columns(self);
}

lh_usize_t
lh_os_system_megadrive_tiles_get_run_rows(const lh_os_system_megadrive_tiles_t *self, lh_usize_t y,
                                          lh_usize_t count)
{
    return lh_os_system_megadrive_tiles_is_by_columns(self)
               ? count
               : lh_math_min(count, LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE - lh_bit_and(y, 7U));
}

lh_usize_t
lh_os_system_megadrive_tiles_get_line_column(const lh_os_system_megadrive_tiles_t *self,
                                             lh_usize_t line)
{
    return lh_os_system_megadrive_tiles_is_by_columns(self) ? line : 0U;
}

lh_usize_t
lh_os_system_megadrive_tiles_get_line_row(const lh_os_system_megadrive_tiles_t *self,
                                          lh_usize_t line)
{
    return lh_os_system_megadrive_tiles_is_by_columns(self) ? 0U : line;
}

lh_usize_t
lh_os_system_megadrive_tiles_get_line_size_of_bytes(const lh_os_system_megadrive_tiles_t *self)
{
    return lh_os_system_megadrive_tiles_get_line_tiles(self) *
           LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE;
}

lh_usize_t
lh_os_system_megadrive_tiles_get_size_of_bytes(const lh_os_system_megadrive_tiles_t *self)
{
    return lh_bit_shl(
        lh_numeric_mul_u16_full(
            lh_cast_static(lh_u16_t, lh_os_system_megadrive_tiles_get_lines(self)),
            lh_cast_static(lh_u16_t, lh_os_system_megadrive_tiles_get_line_tiles(self))),
        5U);
}

lh_usize_t
lh_os_system_megadrive_tiles_get_step_across(const lh_os_system_megadrive_tiles_t *self)
{
    return lh_os_system_megadrive_tiles_is_by_columns(self)
               ? lh_os_system_megadrive_tiles_get_line_size_of_bytes(self)
               : LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE;
}

lh_usize_t
lh_os_system_megadrive_tiles_get_step_down(const lh_os_system_megadrive_tiles_t *self)
{
    return lh_os_system_megadrive_tiles_is_by_columns(self)
               ? LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE
               : lh_os_system_megadrive_tiles_get_line_size_of_bytes(self);
}

const lh_byte_t *
lh_os_system_megadrive_tiles_get_line(const lh_os_system_megadrive_tiles_t *self, lh_usize_t line)
{
    return lh_ptr_add_by_offset(
        const lh_byte_t, lh_os_system_megadrive_tiles_get_data(self),
        lh_numeric_mul_u16_full(
            lh_cast_static(lh_u16_t, line),
            lh_cast_static(lh_u16_t, lh_os_system_megadrive_tiles_get_line_size_of_bytes(self))));
}

lh_usize_t
lh_os_system_megadrive_tiles_get_offset(const lh_os_system_megadrive_tiles_t *self,
                                        lh_math_scalar_t x, lh_math_scalar_t y)
{
    const lh_math_rect_t *area = lh_os_system_megadrive_tiles_get_area(self);
    const lh_usize_t local_x = lh_cast_static(lh_usize_t, x - lh_math_rect_get_x(area));
    const lh_usize_t local_y = lh_cast_static(lh_usize_t, y - lh_math_rect_get_y(area));
    const lh_usize_t col = lh_bit_shr(local_x, 3);
    const lh_usize_t row = lh_bit_shr(local_y, 3);
    /* Tile index fits in 16 bits (at most 1120 tiles on the screen); multiply
       the small counts first and shift by 32 bytes per tile afterwards. */
    const lh_usize_t tile_index =
        lh_os_system_megadrive_tiles_is_by_columns(self)
            ? (lh_math_is_zero(col)
                   ? 0U
                   : lh_numeric_mul_u16_full(
                         lh_cast_static(lh_u16_t, col),
                         lh_cast_static(lh_u16_t, lh_os_system_megadrive_tiles_get_rows(self)))) +
                  row
            : (lh_math_is_zero(row)
                   ? 0U
                   : lh_numeric_mul_u16_full(
                         lh_cast_static(lh_u16_t, row),
                         lh_cast_static(lh_u16_t,
                                        lh_os_system_megadrive_tiles_get_columns(self)))) +
                  col;
    return lh_bit_shl(tile_index, 5U) + lh_bit_shl(lh_bit_and(local_y, 7U), 2U) +
           lh_bit_shr(lh_bit_and(local_x, 7U), 1);
}

lh_void
lh_os_system_megadrive_tiles_clear(lh_os_system_megadrive_tiles_t *self, lh_u8_t index)
{
    lh_memory_set(lh_os_system_megadrive_tiles_get_data_mut(self),
                  lh_os_system_megadrive_tiles_get_size_of_bytes(self),
                  lh_os_system_megadrive_tiles_get_pair(index));
}

lh_u8_t
lh_os_system_megadrive_tiles_get_index(const lh_os_system_megadrive_tiles_t *self,
                                       lh_math_scalar_t x, lh_math_scalar_t y)
{
    const lh_byte_t pair = lh_os_system_megadrive_tiles_get_data(
        self)[lh_os_system_megadrive_tiles_get_offset(self, x, y)];
    const lh_usize_t local_x = lh_cast_static(
        lh_usize_t, x - lh_math_rect_get_x(lh_os_system_megadrive_tiles_get_area(self)));
    return lh_cast_static(lh_u8_t, lh_math_is_zero(lh_bit_and(local_x, 1U))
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
    const lh_usize_t local_x = lh_cast_static(
        lh_usize_t, x - lh_math_rect_get_x(lh_os_system_megadrive_tiles_get_area(self)));
    *pair =
        lh_math_is_zero(lh_bit_and(local_x, 1U))
            ? lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_and(*pair, 0x0FU), lh_bit_shl(index, 4)))
            : lh_cast_static(lh_byte_t, lh_bit_or(lh_bit_and(*pair, 0xF0U), index));
}

lh_void
lh_os_system_megadrive_tiles_fill_rect_inside(lh_os_system_megadrive_tiles_t *self,
                                              const lh_math_rect_t *rect, lh_u8_t index)
{
    lh_return_if(lh_math_rect_is_empty(rect));
    const lh_math_rect_t *area = lh_os_system_megadrive_tiles_get_area(self);
    const lh_math_scalar_t ax = lh_math_rect_get_x(area);
    const lh_math_scalar_t ay = lh_math_rect_get_y(area);
    const lh_math_scalar_t y0 = lh_math_rect_get_y(rect);
    const lh_usize_t left = lh_cast_static(lh_usize_t, lh_math_rect_get_x(rect) - ax);
    const lh_usize_t right = left + lh_cast_static(lh_usize_t, lh_math_rect_get_width(rect));
    const lh_usize_t top = lh_cast_static(lh_usize_t, y0 - ay);
    const lh_usize_t count = lh_cast_static(lh_usize_t, lh_math_rect_get_height(rect));
    const lh_u32_t word = lh_os_system_megadrive_tiles_get_word(index);
    const lh_usize_t first = lh_bit_shr(left, 3);
    const lh_usize_t last = lh_bit_shr(right - 1U, 3);
    const lh_u32_t first_mask = lh_os_system_megadrive_tiles_get_mask(
        lh_bit_and(left, 7U), lh_math_min(right - lh_bit_shl(first, 3), 8U));
    const lh_u32_t last_mask =
        lh_os_system_megadrive_tiles_get_mask(0U, right - lh_bit_shl(last, 3));
    lh_byte_t *column_at = lh_ptr_add_by_offset(
        lh_byte_t, lh_os_system_megadrive_tiles_get_data_mut(self),
        lh_os_system_megadrive_tiles_get_offset(
            self, ax + lh_cast_static(lh_math_scalar_t, lh_bit_shl(first, 3)), y0));

    if (lh_os_system_megadrive_tiles_is_by_columns(self))
    {
        const lh_usize_t across = lh_bit_shl(lh_os_system_megadrive_tiles_get_rows(self), 5U);
        lh_os_system_megadrive_tiles_fill_column(lh_cast_reinterpret(lh_u32_t *, column_at), count,
                                                 word, first_mask);
        if (first < last)
        {
            lh_byte_t *const last_at =
                lh_ptr_add_by_offset(lh_byte_t, column_at,
                                     lh_numeric_mul_u16_full(lh_cast_static(lh_u16_t, last - first),
                                                             lh_cast_static(lh_u16_t, across)));
            for (column_at = lh_ptr_add_by_offset(lh_byte_t, column_at, across);
                 column_at != last_at;
                 column_at = lh_ptr_add_by_offset(lh_byte_t, column_at, across))
            {
                lh_os_system_megadrive_tiles_fill_column(lh_cast_reinterpret(lh_u32_t *, column_at),
                                                         count, word, 0xFFFFFFFFUL);
            }
            lh_os_system_megadrive_tiles_fill_column(lh_cast_reinterpret(lh_u32_t *, last_at),
                                                     count, word, last_mask);
        }
        return;
    }

    if (lh_bit_and(top, 7U) + count <= LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE)
    {
        lh_os_system_megadrive_tiles_fill_column(lh_cast_reinterpret(lh_u32_t *, column_at), count,
                                                 word, first_mask);
        if (first < last)
        {
            column_at = lh_ptr_add_by_offset(lh_byte_t, column_at,
                                             LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE);
            for (lh_usize_t column = first + 1U; column < last; ++column)
            {
                lh_os_system_megadrive_tiles_fill_column(lh_cast_reinterpret(lh_u32_t *, column_at),
                                                         count, word, 0xFFFFFFFFUL);
                column_at = lh_ptr_add_by_offset(lh_byte_t, column_at,
                                                 LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE);
            }
            lh_os_system_megadrive_tiles_fill_column(lh_cast_reinterpret(lh_u32_t *, column_at),
                                                     count, word, last_mask);
        }
        return;
    }

    const lh_usize_t across = LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE;
    const lh_usize_t gap = lh_bit_shl(lh_os_system_megadrive_tiles_get_columns(self) - 1U, 5U);
    for (lh_usize_t column = first; column <= last; ++column)
    {
        const lh_u32_t mask = lh_math_eq(column, first)  ? first_mask
                              : lh_math_eq(column, last) ? last_mask
                                                         : 0xFFFFFFFFUL;
        lh_byte_t *at = column_at;
        lh_usize_t y = top;
        lh_usize_t rest = count;
        while (lh_math_is_positive(rest))
        {
            const lh_usize_t run =
                lh_math_min(rest, LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE - lh_bit_and(y, 7U));
            lh_os_system_megadrive_tiles_fill_column(lh_cast_reinterpret(lh_u32_t *, at), run, word,
                                                     mask);
            at = lh_ptr_add_by_offset(lh_byte_t, at,
                                      run * LH_OS_SYSTEM_MEGADRIVE_TILES_ROW_PACKED_SIZE + gap);
            y += run;
            rest -= run;
        }
        column_at = lh_ptr_add_by_offset(lh_byte_t, column_at, across);
    }
}

lh_void
lh_os_system_megadrive_tiles_fill_rect(lh_os_system_megadrive_tiles_t *self,
                                       const lh_math_rect_t *rect, lh_u8_t index)
{
    lh_math_rect_t cut;
    lh_return_ifn(lh_math_rect_try_get_intersection(
        rect, lh_os_system_megadrive_tiles_get_area(self), lh_addr_of(cut)));
    lh_os_system_megadrive_tiles_fill_rect_inside(self, lh_addr_of(cut), index);
}

lh_void
lh_os_system_megadrive_tiles_fill_span(lh_os_system_megadrive_tiles_t *self, lh_math_scalar_t x,
                                       lh_math_scalar_t y, lh_math_scalar_t width, lh_u8_t index)
{
    lh_math_rect_t span;
    lh_math_rect_init(lh_addr_of(span), x, y, width, 1);
    lh_os_system_megadrive_tiles_fill_rect(self, lh_addr_of(span), index);
}
