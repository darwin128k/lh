/**
 * @file map.c
 * @brief The Mega Drive's drawing backend that draws into a plane's map.
 */

#include <lh/os/system/megadrive/draw/map.h>

#include <lh/core/bit/endian.h>
#include <lh/core/numeric/mul.h>
#include <lh/os/system/megadrive/tiles.h>

const lh_byte_t *
lh_os_system_megadrive_draw_map_get_cells(const lh_os_system_megadrive_draw_map_t *self)
{
    lh_assert_runtime_ref(self);
    return self->cells;
}

lh_byte_t *
lh_os_system_megadrive_draw_map_get_cells_mut(lh_os_system_megadrive_draw_map_t *self)
{
    lh_assert_runtime_ref(self);
    return self->cells;
}

lh_void
lh_os_system_megadrive_draw_map_set_cells(lh_os_system_megadrive_draw_map_t *self, lh_byte_t *cells)
{
    lh_assert_runtime_ref(self);
    self->cells = cells;
}

lh_usize_t
lh_os_system_megadrive_draw_map_get_cell_count(const lh_os_system_megadrive_draw_map_t *self)
{
    lh_assert_runtime_ref(self);
    return self->cell_count;
}

lh_void
lh_os_system_megadrive_draw_map_set_cell_count(lh_os_system_megadrive_draw_map_t *self,
                                               lh_usize_t cell_count)
{
    lh_assert_runtime_ref(self);
    self->cell_count = cell_count;
}

lh_u16_t
lh_os_system_megadrive_draw_map_get_plane_address(const lh_os_system_megadrive_draw_map_t *self)
{
    lh_assert_runtime_ref(self);
    return self->plane_address;
}

lh_void
lh_os_system_megadrive_draw_map_set_plane_address(lh_os_system_megadrive_draw_map_t *self,
                                                  lh_u16_t plane_address)
{
    lh_assert_runtime_ref(self);
    self->plane_address = plane_address;
}

const lh_os_system_megadrive_tileset_t *
lh_os_system_megadrive_draw_map_get_tileset(const lh_os_system_megadrive_draw_map_t *self)
{
    lh_assert_runtime_ref(self);
    return self->tileset;
}

lh_void
lh_os_system_megadrive_draw_map_set_tileset(lh_os_system_megadrive_draw_map_t *self,
                                            const lh_os_system_megadrive_tileset_t *tileset)
{
    lh_assert_runtime_ref(self);
    self->tileset = tileset;
}

const lh_os_system_megadrive_upload_t *
lh_os_system_megadrive_draw_map_get_upload(const lh_os_system_megadrive_draw_map_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->upload);
}

lh_os_system_megadrive_upload_t *
lh_os_system_megadrive_draw_map_get_upload_mut(lh_os_system_megadrive_draw_map_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->upload);
}

const lh_math_rect_t *
lh_os_system_megadrive_draw_map_get_damage(const lh_os_system_megadrive_draw_map_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->damage);
}

lh_math_rect_t *
lh_os_system_megadrive_draw_map_get_damage_mut(lh_os_system_megadrive_draw_map_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->damage);
}

lh_void
lh_os_system_megadrive_draw_map_set_cell(lh_byte_t *cells, lh_usize_t cell, lh_u16_t tile)
{
    lh_bit_pack_be16_aligned(tile, lh_ptr_add_by_offset(lh_void, cells, cell * 2U));
}

lh_u16_t
lh_os_system_megadrive_draw_map_get_cell(const lh_byte_t *cells, lh_usize_t cell)
{
    return lh_bit_unpack_be16_aligned(lh_ptr_add_by_offset(const lh_void, cells, cell * 2U));
}

lh_usize_t
lh_os_system_megadrive_draw_map_get_flush_bytes(const lh_os_system_megadrive_draw_map_t *self)
{
    return lh_os_system_megadrive_draw_map_get_cell_count(self) * 2U;
}

lh_bool_t
lh_os_system_megadrive_draw_map_try_get_cells(const lh_math_rect_t *rect, lh_math_rect_t *out)
{
    const lh_math_scalar_t left = lh_math_rect_get_x(rect);
    const lh_math_scalar_t top = lh_math_rect_get_y(rect);
    const lh_math_scalar_t right = left + lh_math_rect_get_width(rect);
    const lh_math_scalar_t bottom = top + lh_math_rect_get_height(rect);
    if (right <= left || bottom <= top || right <= 0 || bottom <= 0)
    {
        return lh_bool_false;
    }
    const lh_usize_t first_column =
        left > 0 ? lh_cast_static(lh_usize_t, left / LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE) : 0U;
    const lh_usize_t first_row =
        top > 0 ? lh_cast_static(lh_usize_t, top / LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE) : 0U;
    const lh_usize_t last_column = lh_math_min(
        lh_cast_static(lh_usize_t, (right + LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE - 1) /
                                       LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE),
        LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS);
    const lh_usize_t last_row = lh_math_min(
        lh_cast_static(lh_usize_t, (bottom + LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE - 1) /
                                       LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE),
        LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS);
    if (lh_math_ge(first_column, last_column) || lh_math_ge(first_row, last_row))
    {
        return lh_bool_false;
    }
    lh_math_rect_init(out, lh_cast_static(lh_math_scalar_t, first_column),
                      lh_cast_static(lh_math_scalar_t, first_row),
                      lh_cast_static(lh_math_scalar_t, last_column - first_column),
                      lh_cast_static(lh_math_scalar_t, last_row - first_row));
    return lh_bool_true;
}

lh_void
lh_os_system_megadrive_draw_map_init(lh_os_system_megadrive_draw_map_t *self, lh_byte_t *cells,
                                     lh_usize_t cell_count, lh_u16_t plane_address,
                                     const lh_os_system_megadrive_tileset_t *tileset,
                                     lh_usize_t budget)
{
    lh_runtime_check_ifn(cell_count >= LH_OS_SYSTEM_MEGADRIVE_DRAW_MAP_CELLS,
                         lh_runtime_error_code_out_of_range,
                         "the Mega Drive map backend's map is too small for a plane");
    lh_os_system_megadrive_draw_map_set_cells(self, cells);
    lh_os_system_megadrive_draw_map_set_cell_count(self, cell_count);
    lh_os_system_megadrive_draw_map_set_plane_address(self, plane_address);
    lh_os_system_megadrive_draw_map_set_tileset(self, tileset);
    lh_os_system_megadrive_upload_init(lh_os_system_megadrive_draw_map_get_upload_mut(self),
                                       budget);
    lh_math_rect_init(lh_os_system_megadrive_draw_map_get_damage_mut(self), 0, 0,
                      LH_OS_SYSTEM_MEGADRIVE_SCREEN_COLUMNS, LH_OS_SYSTEM_MEGADRIVE_SCREEN_ROWS);
    const lh_u16_t backdrop = lh_os_system_megadrive_tileset_get_tile_index(tileset, 0U);
    for (lh_usize_t cell = 0U; cell < cell_count; ++cell)
    {
        lh_os_system_megadrive_draw_map_set_cell(cells, cell, backdrop);
    }
}

lh_void
lh_os_system_megadrive_draw_map_begin(lh_ptr context, const lh_math_rect_t *damage)
{
    lh_os_system_megadrive_draw_map_t *self =
        lh_cast_static(lh_os_system_megadrive_draw_map_t *, context);
    lh_math_rect_t cells;
    if (lh_os_system_megadrive_draw_map_try_get_cells(damage, &cells))
    {
        lh_math_rect_copy(&cells, lh_os_system_megadrive_draw_map_get_damage_mut(self));
        return;
    }
    lh_math_rect_init_empty(lh_os_system_megadrive_draw_map_get_damage_mut(self));
}

lh_void
lh_os_system_megadrive_draw_map_fill_rect(lh_ptr context, const lh_math_rect_t *rect,
                                          lh_u32_t color)
{
    lh_os_system_megadrive_draw_map_t *self =
        lh_cast_static(lh_os_system_megadrive_draw_map_t *, context);
    lh_math_rect_t cells;
    if (!lh_os_system_megadrive_draw_map_try_get_cells(rect, &cells))
    {
        return;
    }
    lh_math_rect_t visible;
    if (!lh_math_rect_try_get_intersection(&cells, lh_os_system_megadrive_draw_map_get_damage(self),
                                           &visible))
    {
        return;
    }
    const lh_u16_t tile = lh_os_system_megadrive_tileset_get_tile_index(
        lh_os_system_megadrive_draw_map_get_tileset(self), lh_cast_static(lh_u8_t, color));
    const lh_usize_t first_column = lh_cast_static(lh_usize_t, lh_math_rect_get_x(&visible));
    const lh_usize_t first_row = lh_cast_static(lh_usize_t, lh_math_rect_get_y(&visible));
    const lh_usize_t last_column =
        first_column + lh_cast_static(lh_usize_t, lh_math_rect_get_width(&visible));
    const lh_usize_t last_row =
        first_row + lh_cast_static(lh_usize_t, lh_math_rect_get_height(&visible));
    lh_byte_t *cells_mut = lh_os_system_megadrive_draw_map_get_cells_mut(self);
    for (lh_usize_t row = first_row; row < last_row; ++row)
    {
        const lh_usize_t at = lh_numeric_mul_u16_full(lh_cast_static(lh_u16_t, row),
                                                      LH_OS_SYSTEM_MEGADRIVE_SCREEN_PLANE_COLUMNS);
        for (lh_usize_t column = first_column; column < last_column; ++column)
        {
            lh_os_system_megadrive_draw_map_set_cell(cells_mut, at + column, tile);
        }
    }
}

lh_void
lh_os_system_megadrive_draw_map_flush(lh_os_system_megadrive_draw_map_t *self)
{
    lh_os_system_megadrive_upload_send(lh_os_system_megadrive_draw_map_get_upload_mut(self),
                                       lh_os_system_megadrive_draw_map_get_cells(self),
                                       lh_os_system_megadrive_draw_map_get_plane_address(self),
                                       lh_os_system_megadrive_draw_map_get_flush_bytes(self));
}

lh_void
lh_os_system_megadrive_draw_map_init_backend(lh_draw_backend_t *backend)
{
    lh_draw_backend_init(backend);
    lh_draw_backend_set_begin(backend, lh_os_system_megadrive_draw_map_begin);
    lh_draw_backend_set_fill_rect(backend, lh_os_system_megadrive_draw_map_fill_rect);
}
