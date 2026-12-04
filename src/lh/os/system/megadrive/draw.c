/**
 * @file draw.c
 * @brief The Mega Drive's drawing backend: tiles in RAM, a queue of pieces,
 *        DMA in blank.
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

lh_bool_t
lh_os_system_megadrive_draw_is_clearing(const lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return self->clears;
}

lh_void
lh_os_system_megadrive_draw_set_clears(lh_os_system_megadrive_draw_t *self, lh_bool_t clears)
{
    lh_assert_runtime_ref(self);
    self->clears = clears;
}

lh_math_rect_t *
lh_os_system_megadrive_draw_get_areas_mut(lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return self->areas;
}

lh_void
lh_os_system_megadrive_draw_set_areas(lh_os_system_megadrive_draw_t *self, lh_math_rect_t *areas)
{
    lh_assert_runtime_ref(self);
    self->areas = areas;
}

lh_usize_t
lh_os_system_megadrive_draw_get_area_capacity(const lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return self->area_capacity;
}

lh_void
lh_os_system_megadrive_draw_set_area_capacity(lh_os_system_megadrive_draw_t *self,
                                              lh_usize_t area_capacity)
{
    lh_assert_runtime_ref(self);
    self->area_capacity = area_capacity;
}

lh_usize_t
lh_os_system_megadrive_draw_get_queued(const lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return self->queued;
}

lh_void
lh_os_system_megadrive_draw_set_queued(lh_os_system_megadrive_draw_t *self, lh_usize_t queued)
{
    lh_assert_runtime_ref(self);
    self->queued = queued;
}

lh_usize_t
lh_os_system_megadrive_draw_get_filled(const lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return self->filled;
}

lh_void
lh_os_system_megadrive_draw_set_filled(lh_os_system_megadrive_draw_t *self, lh_usize_t filled)
{
    lh_assert_runtime_ref(self);
    self->filled = filled;
}

lh_os_system_megadrive_tiles_order_t
lh_os_system_megadrive_draw_get_order(const lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return self->order;
}

lh_void
lh_os_system_megadrive_draw_set_order(lh_os_system_megadrive_draw_t *self,
                                      lh_os_system_megadrive_tiles_order_t order)
{
    lh_assert_runtime_ref(self);
    self->order = order;
}

lh_os_system_megadrive_tiles_t *
lh_os_system_megadrive_draw_get_tiles_mut(lh_os_system_megadrive_draw_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->tiles);
}

lh_void
lh_os_system_megadrive_draw_init(lh_os_system_megadrive_draw_t *self, lh_byte_t *buffer,
                                 lh_usize_t capacity, lh_usize_t budget, lh_math_rect_t *areas,
                                 lh_usize_t area_capacity,
                                 lh_os_system_megadrive_tiles_order_t order)
{
    lh_os_system_megadrive_draw_set_buffer(self, buffer);
    lh_os_system_megadrive_draw_set_capacity(self, capacity);
    lh_os_system_megadrive_draw_set_budget(self, budget);
    lh_os_system_megadrive_draw_set_used(self, 0U);
    lh_os_system_megadrive_draw_set_clears(self, lh_bool_true);
    lh_os_system_megadrive_draw_set_areas(self, areas);
    lh_os_system_megadrive_draw_set_area_capacity(self, area_capacity);
    lh_os_system_megadrive_draw_set_queued(self, 0U);
    lh_os_system_megadrive_draw_set_filled(self, 0U);
    lh_os_system_megadrive_draw_set_order(self, order);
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
lh_os_system_megadrive_draw_fill_rect(lh_ptr context, const lh_math_rect_t *rect, lh_u32_t color)
{
    lh_os_system_megadrive_tiles_fill_rect(lh_os_system_megadrive_draw_get_tiles_mut(lh_cast_static(
                                               lh_os_system_megadrive_draw_t *, context)),
                                           rect, lh_cast_static(lh_u8_t, color));
}

lh_void
lh_os_system_megadrive_draw_end(lh_ptr context)
{
    lh_os_system_megadrive_draw_t *self = lh_cast_static(lh_os_system_megadrive_draw_t *, context);
    lh_os_system_megadrive_tiles_t *tiles = lh_os_system_megadrive_draw_get_tiles_mut(self);
    const lh_usize_t queued = lh_os_system_megadrive_draw_get_queued(self);
    lh_os_system_megadrive_draw_get_areas_mut(self)[queued] =
        *lh_os_system_megadrive_tiles_get_area(tiles);
    lh_os_system_megadrive_draw_set_queued(self, queued + 1U);
    lh_os_system_megadrive_draw_set_filled(
        self, lh_os_system_megadrive_draw_get_filled(self) +
                  lh_os_system_megadrive_tiles_get_size_of_bytes(tiles));
}

lh_void
lh_os_system_megadrive_draw_send(lh_os_system_megadrive_draw_t *self, const lh_byte_t *source,
                                 lh_usize_t address, lh_usize_t bytes)
{
    const lh_usize_t budget = lh_os_system_megadrive_draw_get_budget(self);
    while (lh_math_is_positive(bytes))
    {
        const lh_usize_t part = lh_math_min(bytes, budget);
        lh_os_system_megadrive_draw_reserve(self, part);
        lh_os_system_megadrive_vdp_dma_to_vram(source, lh_cast_static(lh_u16_t, address),
                                               lh_cast_static(lh_u16_t, part / 2U));
        source = lh_ptr_add_by_offset(const lh_byte_t, source, part);
        address += part;
        bytes -= part;
    }
}

lh_void
lh_os_system_megadrive_draw_flush(lh_os_system_megadrive_draw_t *self)
{
    /* The run being gathered: the next line joins it when it follows it
       both in RAM and in VRAM. */
    const lh_byte_t *run = lh_null;
    lh_usize_t run_address = 0U;
    lh_usize_t run_bytes = 0U;
    lh_usize_t offset = 0U;
    const lh_math_rect_t *areas = lh_os_system_megadrive_draw_get_areas_mut(self);
    const lh_usize_t queued = lh_os_system_megadrive_draw_get_queued(self);
    const lh_os_system_megadrive_tiles_order_t order = lh_os_system_megadrive_draw_get_order(self);
    for (lh_usize_t i = 0U; i < queued; ++i)
    {
        lh_os_system_megadrive_tiles_t piece;
        lh_os_system_megadrive_tiles_init(
            lh_addr_of(piece),
            lh_ptr_add_by_offset(lh_byte_t, lh_os_system_megadrive_draw_get_buffer_mut(self),
                                 offset),
            lh_addr_of(areas[i]), order);
        const lh_usize_t left =
            lh_cast_static(lh_usize_t, lh_math_rect_get_x(lh_addr_of(areas[i])) /
                                           LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE);
        const lh_usize_t top =
            lh_cast_static(lh_usize_t, lh_math_rect_get_y(lh_addr_of(areas[i])) /
                                           LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE);
        const lh_usize_t bytes =
            lh_os_system_megadrive_tiles_get_line_size_of_bytes(lh_addr_of(piece));
        const lh_usize_t lines = lh_os_system_megadrive_tiles_get_lines(lh_addr_of(piece));
        for (lh_usize_t line = 0U; line < lines; ++line)
        {
            const lh_byte_t *source =
                lh_os_system_megadrive_tiles_get_line(lh_addr_of(piece), line);
            const lh_usize_t address = lh_os_system_megadrive_screen_get_tile_address(
                order,
                lh_cast_static(lh_u16_t, left + lh_os_system_megadrive_tiles_get_line_column(
                                                    lh_addr_of(piece), line)),
                lh_cast_static(lh_u16_t, top + lh_os_system_megadrive_tiles_get_line_row(
                                                   lh_addr_of(piece), line)));
            const lh_bool_t joins =
                lh_math_is_positive(run_bytes) &&
                lh_ptr_eq(lh_ptr_add_by_offset(const lh_byte_t, run, run_bytes), source) &&
                run_address + run_bytes == address;
            if (joins)
            {
                run_bytes += bytes;
                continue;
            }
            lh_os_system_megadrive_draw_send(self, run, run_address, run_bytes);
            run = source;
            run_address = address;
            run_bytes = bytes;
        }
        offset += lh_os_system_megadrive_tiles_get_size_of_bytes(lh_addr_of(piece));
    }
    lh_os_system_megadrive_draw_send(self, run, run_address, run_bytes);
    lh_os_system_megadrive_draw_set_queued(self, 0U);
    lh_os_system_megadrive_draw_set_filled(self, 0U);
}

lh_void
lh_os_system_megadrive_draw_begin(lh_ptr context, const lh_math_rect_t *damage)
{
    lh_os_system_megadrive_draw_t *self = lh_cast_static(lh_os_system_megadrive_draw_t *, context);
    lh_os_system_megadrive_tiles_t *tiles = lh_os_system_megadrive_draw_get_tiles_mut(self);
    lh_os_system_megadrive_tiles_init(tiles, lh_os_system_megadrive_draw_get_buffer_mut(self),
                                      damage, lh_os_system_megadrive_draw_get_order(self));
    const lh_usize_t size = lh_os_system_megadrive_tiles_get_size_of_bytes(tiles);
    const lh_usize_t capacity = lh_os_system_megadrive_draw_get_capacity(self);
    lh_runtime_check_ifn(size <= capacity, lh_runtime_error_code_out_of_range,
                         "a piece larger than the Mega Drive backend's buffer");
    const lh_bool_t full = lh_os_system_megadrive_draw_get_filled(self) + size > capacity ||
                           lh_os_system_megadrive_draw_get_queued(self) >=
                               lh_os_system_megadrive_draw_get_area_capacity(self);
    if (full)
    {
        lh_os_system_megadrive_draw_flush(self);
    }
    lh_os_system_megadrive_tiles_set_data(
        tiles, lh_ptr_add_by_offset(lh_byte_t, lh_os_system_megadrive_draw_get_buffer_mut(self),
                                    lh_os_system_megadrive_draw_get_filled(self)));
    if (lh_os_system_megadrive_draw_is_clearing(self))
    {
        lh_os_system_megadrive_tiles_clear(tiles, 0U);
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
