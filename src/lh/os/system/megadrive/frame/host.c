/**
 * @file host.c
 * @brief The Mega Drive's frame host: the chain a frame goes through, owned.
 */

#include <lh/os/system/megadrive/frame/host.h>

#include <lh/core/assert/runtime.h>

const lh_os_system_megadrive_draw_map_t *
lh_os_system_megadrive_frame_host_get_map(const lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->map);
}

lh_os_system_megadrive_draw_map_t *
lh_os_system_megadrive_frame_host_get_map_mut(lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->map);
}

const lh_draw_backend_t *
lh_os_system_megadrive_frame_host_get_map_table(const lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->map_table);
}

lh_draw_backend_t *
lh_os_system_megadrive_frame_host_get_map_table_mut(lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->map_table);
}

const lh_draw_palette_t *
lh_os_system_megadrive_frame_host_get_palette(const lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->palette);
}

lh_draw_palette_t *
lh_os_system_megadrive_frame_host_get_palette_mut(lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->palette);
}

const lh_draw_converter_t *
lh_os_system_megadrive_frame_host_get_converter(const lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->converter);
}

lh_draw_converter_t *
lh_os_system_megadrive_frame_host_get_converter_mut(lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->converter);
}

const lh_draw_backend_t *
lh_os_system_megadrive_frame_host_get_converter_table(
    const lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->converter_table);
}

lh_draw_backend_t *
lh_os_system_megadrive_frame_host_get_converter_table_mut(lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->converter_table);
}

const lh_draw_machine_t *
lh_os_system_megadrive_frame_host_get_machine(const lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->machine);
}

lh_draw_machine_t *
lh_os_system_megadrive_frame_host_get_machine_mut(lh_os_system_megadrive_frame_host_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->machine);
}

lh_usize_t
lh_os_system_megadrive_frame_host_get_flush_bytes(const lh_os_system_megadrive_frame_host_t *self)
{
    return lh_os_system_megadrive_draw_map_get_flush_bytes(
        lh_os_system_megadrive_frame_host_get_map(self));
}

lh_void
lh_os_system_megadrive_frame_host_init(lh_os_system_megadrive_frame_host_t *self, lh_byte_t *cells,
                                       lh_usize_t cell_count, lh_u16_t plane_address,
                                       const lh_os_system_megadrive_tileset_t *tileset,
                                       const lh_u32_t *colors, lh_usize_t color_count,
                                       lh_usize_t budget)
{
    lh_os_system_megadrive_draw_map_init(lh_os_system_megadrive_frame_host_get_map_mut(self), cells,
                                         cell_count, plane_address, tileset, budget);
    lh_os_system_megadrive_draw_map_init_backend(
        lh_os_system_megadrive_frame_host_get_map_table_mut(self));
    lh_draw_palette_init(lh_os_system_megadrive_frame_host_get_palette_mut(self), colors,
                         color_count);
    lh_draw_converter_init(lh_os_system_megadrive_frame_host_get_converter_mut(self),
                           lh_draw_palette_try_convert,
                           lh_os_system_megadrive_frame_host_get_palette_mut(self),
                           lh_os_system_megadrive_frame_host_get_map_table(self),
                           lh_os_system_megadrive_frame_host_get_map_mut(self));
    lh_draw_converter_backend_init(lh_os_system_megadrive_frame_host_get_converter_table_mut(self));
    lh_draw_machine_init(lh_os_system_megadrive_frame_host_get_machine_mut(self),
                         lh_os_system_megadrive_frame_host_get_converter_table(self),
                         lh_os_system_megadrive_frame_host_get_converter_mut(self));
}

lh_bool_t
lh_os_system_megadrive_frame_host_try_play(lh_os_system_megadrive_frame_host_t *self,
                                           const lh_byte_t *data, lh_usize_t size,
                                           const lh_math_rect_t *damage)
{
    return lh_draw_machine_try_play(lh_os_system_megadrive_frame_host_get_machine_mut(self), data,
                                    size, damage);
}

lh_void
lh_os_system_megadrive_frame_host_play(lh_os_system_megadrive_frame_host_t *self,
                                       const lh_byte_t *data, lh_usize_t size,
                                       const lh_math_rect_t *damage)
{
    lh_runtime_check_ifn(lh_os_system_megadrive_frame_host_try_play(self, data, size, damage),
                         lh_runtime_error_code_not_accepted);
}

lh_void
lh_os_system_megadrive_frame_host_flush(lh_os_system_megadrive_frame_host_t *self)
{
    lh_os_system_megadrive_draw_map_flush(lh_os_system_megadrive_frame_host_get_map_mut(self));
}

lh_bool_t
lh_os_system_megadrive_frame_host_try_frame(lh_os_system_megadrive_frame_host_t *self,
                                            const lh_byte_t *data, lh_usize_t size,
                                            const lh_math_rect_t *damage)
{
    const lh_bool_t played = lh_os_system_megadrive_frame_host_try_play(self, data, size, damage);
    lh_os_system_megadrive_frame_host_flush(self);
    return played;
}

lh_void
lh_os_system_megadrive_frame_host_frame(lh_os_system_megadrive_frame_host_t *self,
                                        const lh_byte_t *data, lh_usize_t size,
                                        const lh_math_rect_t *damage)
{
    lh_runtime_check_ifn(lh_os_system_megadrive_frame_host_try_frame(self, data, size, damage),
                         lh_runtime_error_code_not_accepted);
}
