/**
 * @file draw.c
 * @brief The Mega Drive's drawing backend: tiles in RAM, DMA in blank.
 */

#include <lh/os/system/megadrive/draw.h>

#include <lh/core/assert/runtime.h>
#include <lh/os/system/megadrive/screen.h>
#include <lh/os/system/megadrive/vdp.h>

lh_byte_t *
lh_os_system_megadrive_draw_get_buffer_mut(lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return self->buffer;
}

lh_void
lh_os_system_megadrive_draw_set_buffer(lh_os_system_megadrive_draw_t *self, lh_byte_t *buffer)
{
    lh_assert_runtime_ref(self);
    self->buffer = buffer;
}

lh_usize_t
lh_os_system_megadrive_draw_get_capacity(const lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return self->capacity;
}

lh_void
lh_os_system_megadrive_draw_set_capacity(lh_os_system_megadrive_draw_t *self, lh_usize_t capacity)
{
    lh_assert_runtime_ref(self);
    self->capacity = capacity;
}

lh_usize_t
lh_os_system_megadrive_draw_get_budget(const lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return self->budget;
}

lh_void
lh_os_system_megadrive_draw_set_budget(lh_os_system_megadrive_draw_t *self, lh_usize_t budget)
{
    lh_assert_runtime_ref(self);
    self->budget = budget;
}

lh_usize_t
lh_os_system_megadrive_draw_get_used(const lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return self->used;
}

lh_void
lh_os_system_megadrive_draw_set_used(lh_os_system_megadrive_draw_t *self, lh_usize_t used)
{
    lh_assert_runtime_ref(self);
    self->used = used;
}

lh_os_system_megadrive_tiles_t *
lh_os_system_megadrive_draw_get_tiles_mut(lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->tiles);
}

lh_void
lh_os_system_megadrive_draw_init(lh_os_system_megadrive_draw_t *self, lh_byte_t *buffer,
                                 lh_usize_t capacity, lh_usize_t budget)
{
    lh_os_system_megadrive_draw_set_buffer(self, buffer);
    lh_os_system_megadrive_draw_set_capacity(self, capacity);
    lh_os_system_megadrive_draw_set_budget(self, budget);
    lh_os_system_megadrive_draw_set_used(self, 0U);
}

lh_void
lh_os_system_megadrive_draw_reserve(lh_os_system_megadrive_draw_t *self, lh_usize_t bytes)
{
    const lh_usize_t used = lh_os_system_megadrive_draw_get_used(self);
    const lh_bool_t fits =
        lh_os_system_megadrive_vdp_is_vblank(lh_os_system_megadrive_vdp_get_status()) &&
        used + bytes <= lh_os_system_megadrive_draw_get_budget(self);
    if (fits)
    {
        lh_os_system_megadrive_draw_set_used(self, used + bytes);
        return;
    }
    lh_os_system_megadrive_vdp_wait_vblank_start();
    lh_os_system_megadrive_draw_set_used(self, bytes);
}

lh_void
lh_os_system_megadrive_draw_begin(lh_ptr context, const lh_math_rect_t *damage)
{
    lh_os_system_megadrive_draw_t *self = lh_cast_static(lh_os_system_megadrive_draw_t *, context);
    lh_os_system_megadrive_tiles_t *tiles = lh_os_system_megadrive_draw_get_tiles_mut(self);
    lh_os_system_megadrive_tiles_init(tiles, lh_os_system_megadrive_draw_get_buffer_mut(self),
                                      damage);
    lh_runtime_check_ifn(lh_os_system_megadrive_tiles_get_size_of_bytes(tiles) <=
                             lh_os_system_megadrive_draw_get_capacity(self),
                         lh_runtime_error_code_out_of_range,
                         "a piece larger than the Mega Drive backend's buffer");
    lh_os_system_megadrive_tiles_clear(tiles, 0U);
}

lh_void
lh_os_system_megadrive_draw_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_os_system_megadrive_tiles_fill_rect(lh_os_system_megadrive_draw_get_tiles_mut(lh_cast_static(
                                               lh_os_system_megadrive_draw_t *, context)),
                                           rect, lh_cast_static(lh_u8_t, color));
}

lh_void
lh_os_system_megadrive_draw_upload_row(lh_os_system_megadrive_draw_t *self, lh_usize_t row)
{
    lh_os_system_megadrive_tiles_t *tiles = lh_os_system_megadrive_draw_get_tiles_mut(self);
    const lh_math_rect_t *area = lh_os_system_megadrive_tiles_get_area(tiles);
    const lh_usize_t bytes = lh_os_system_megadrive_tiles_get_row_size_of_bytes(tiles);
    const lh_u16_t column =
        lh_cast_static(lh_u16_t, lh_math_rect_get_x(area) / LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE);
    const lh_u16_t top =
        lh_cast_static(lh_u16_t, lh_math_rect_get_y(area) / LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE);
    lh_os_system_megadrive_draw_reserve(self, bytes);
    lh_os_system_megadrive_vdp_dma_to_vram(
        lh_os_system_megadrive_tiles_get_row(tiles, row),
        lh_os_system_megadrive_screen_get_tile_address(column, lh_cast_static(lh_u16_t, top + row)),
        lh_cast_static(lh_u16_t, bytes / 2U));
}

lh_void
lh_os_system_megadrive_draw_end(lh_ptr context)
{
    lh_os_system_megadrive_draw_t *self = lh_cast_static(lh_os_system_megadrive_draw_t *, context);
    const lh_usize_t rows =
        lh_os_system_megadrive_tiles_get_rows(lh_os_system_megadrive_draw_get_tiles_mut(self));
    for (lh_usize_t row = 0U; row < rows; ++row)
    {
        lh_os_system_megadrive_draw_upload_row(self, row);
    }
}

lh_void
lh_os_system_megadrive_draw_init_backend(lh_draw_backend_t *backend)
{
    lh_draw_backend_init(backend);
    lh_draw_backend_set_begin(backend, lh_os_system_megadrive_draw_begin);
    lh_draw_backend_set_fill_rect(backend, lh_os_system_megadrive_draw_fill_rect);
    lh_draw_backend_set_end(backend, lh_os_system_megadrive_draw_end);
}
