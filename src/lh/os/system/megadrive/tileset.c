/**
 * @file tileset.c
 * @brief The Mega Drive's tileset: the solid tiles of a line of CRAM.
 */

#include <lh/os/system/megadrive/tileset.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/memory/std.h>
#include <lh/os/system/megadrive/cram.h>
#include <lh/os/system/megadrive/tiles.h>

lh_byte_t *
lh_os_system_megadrive_tileset_get_buffer_mut(lh_os_system_megadrive_tileset_t *self)
{
    lh_assert_runtime_ref(self);
    return self->buffer;
}

lh_void
lh_os_system_megadrive_tileset_set_buffer(lh_os_system_megadrive_tileset_t *self, lh_byte_t *buffer)
{
    lh_assert_runtime_ref(self);
    self->buffer = buffer;
}

lh_usize_t
lh_os_system_megadrive_tileset_get_capacity(const lh_os_system_megadrive_tileset_t *self)
{
    lh_assert_runtime_ref(self);
    return self->capacity;
}

lh_void
lh_os_system_megadrive_tileset_set_capacity(lh_os_system_megadrive_tileset_t *self,
                                            lh_usize_t capacity)
{
    lh_assert_runtime_ref(self);
    self->capacity = capacity;
}

lh_u16_t
lh_os_system_megadrive_tileset_get_address(const lh_os_system_megadrive_tileset_t *self)
{
    lh_assert_runtime_ref(self);
    return self->address;
}

lh_void
lh_os_system_megadrive_tileset_set_address(lh_os_system_megadrive_tileset_t *self, lh_u16_t address)
{
    lh_assert_runtime_ref(self);
    self->address = address;
}

const lh_os_system_megadrive_upload_t *
lh_os_system_megadrive_tileset_get_upload(const lh_os_system_megadrive_tileset_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->upload);
}

lh_os_system_megadrive_upload_t *
lh_os_system_megadrive_tileset_get_upload_mut(lh_os_system_megadrive_tileset_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->upload);
}

lh_void
lh_os_system_megadrive_tileset_init(lh_os_system_megadrive_tileset_t *self, lh_byte_t *buffer,
                                    lh_usize_t capacity, lh_u16_t address, lh_usize_t budget)
{
    lh_os_system_megadrive_tileset_set_buffer(self, buffer);
    lh_os_system_megadrive_tileset_set_capacity(self, capacity);
    lh_os_system_megadrive_tileset_set_address(self, address);
    lh_os_system_megadrive_upload_init(lh_os_system_megadrive_tileset_get_upload_mut(self), budget);
}

lh_void
lh_os_system_megadrive_tileset_build(lh_os_system_megadrive_tileset_t *self)
{
    lh_byte_t *buffer = lh_os_system_megadrive_tileset_get_buffer_mut(self);
    lh_runtime_check_ifn(lh_os_system_megadrive_tileset_get_capacity(self) >=
                             LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE,
                         lh_runtime_error_code_out_of_range,
                         "the Mega Drive tileset's buffer is too small for a line of CRAM");
    for (lh_u8_t index = 0U; index < LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS; ++index)
    {
        lh_memory_std_set(
            lh_ptr_add_by_offset(lh_byte_t, buffer,
                                 index * LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE),
            lh_os_system_megadrive_tiles_get_pair(index),
            LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE);
    }
}

lh_void
lh_os_system_megadrive_tileset_send(lh_os_system_megadrive_tileset_t *self)
{
    lh_os_system_megadrive_upload_send(lh_os_system_megadrive_tileset_get_upload_mut(self),
                                       lh_os_system_megadrive_tileset_get_buffer_mut(self),
                                       lh_os_system_megadrive_tileset_get_address(self),
                                       LH_OS_SYSTEM_MEGADRIVE_TILESET_SIZE);
}

lh_u16_t
lh_os_system_megadrive_tileset_get_tile_index(const lh_os_system_megadrive_tileset_t *self,
                                              lh_u8_t index)
{
    const lh_u16_t first =
        lh_cast_static(lh_u16_t, lh_os_system_megadrive_tileset_get_address(self) /
                                     LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE);
    return lh_cast_static(lh_u16_t, first + index);
}
