/**
 * @file upload.c
 * @brief An upload to the Mega Drive's video RAM by DMA in vertical blank.
 */

#include <lh/os/system/megadrive/upload.h>

#include <lh/core/assert/runtime.h>
#include <lh/os/system/megadrive/vdp.h>

lh_usize_t
lh_os_system_megadrive_upload_get_budget(const lh_os_system_megadrive_upload_t *self)
{
    lh_assert_runtime_ref(self);
    return self->budget;
}

lh_void
lh_os_system_megadrive_upload_set_budget(lh_os_system_megadrive_upload_t *self, lh_usize_t budget)
{
    lh_assert_runtime_ref(self);
    self->budget = budget;
}

lh_usize_t
lh_os_system_megadrive_upload_get_used(const lh_os_system_megadrive_upload_t *self)
{
    lh_assert_runtime_ref(self);
    return self->used;
}

lh_void
lh_os_system_megadrive_upload_set_used(lh_os_system_megadrive_upload_t *self, lh_usize_t used)
{
    lh_assert_runtime_ref(self);
    self->used = used;
}

lh_void
lh_os_system_megadrive_upload_init(lh_os_system_megadrive_upload_t *self, lh_usize_t budget)
{
    lh_os_system_megadrive_upload_set_budget(self, budget);
    lh_os_system_megadrive_upload_set_used(self, 0U);
}

lh_usize_t
lh_os_system_megadrive_upload_get_part(const lh_os_system_megadrive_upload_t *self,
                                       lh_usize_t bytes)
{
    return lh_math_min(bytes, lh_os_system_megadrive_upload_get_budget(self));
}

lh_bool_t
lh_os_system_megadrive_upload_has_room(const lh_os_system_megadrive_upload_t *self,
                                       lh_usize_t bytes)
{
    const lh_usize_t budget = lh_os_system_megadrive_upload_get_budget(self);
    const lh_usize_t used = lh_os_system_megadrive_upload_get_used(self);
    return lh_math_le(used, budget) && lh_math_le(bytes, budget - used);
}

lh_void
lh_os_system_megadrive_upload_reserve(lh_os_system_megadrive_upload_t *self, lh_usize_t bytes)
{
    const lh_usize_t used = lh_os_system_megadrive_upload_get_used(self);
    const lh_bool_t fits =
        lh_os_system_megadrive_vdp_is_beam_in_vblank(lh_os_system_megadrive_vdp_get_hv_counter()) &&
        lh_os_system_megadrive_upload_has_room(self, bytes);
    if (fits)
    {
        lh_os_system_megadrive_upload_set_used(self, used + bytes);
        return;
    }
    lh_os_system_megadrive_vdp_wait_vblank_start();
    lh_os_system_megadrive_upload_set_used(self, bytes);
}

lh_void
lh_os_system_megadrive_upload_send(lh_os_system_megadrive_upload_t *self, const lh_byte_t *source,
                                   lh_usize_t address, lh_usize_t bytes)
{
    while (lh_math_is_positive(bytes))
    {
        const lh_usize_t part = lh_os_system_megadrive_upload_get_part(self, bytes);
        lh_os_system_megadrive_upload_reserve(self, part);
        lh_os_system_megadrive_vdp_dma_to_vram(source, lh_cast_static(lh_u16_t, address),
                                               lh_cast_static(lh_u16_t, part / 2U));
        source = lh_ptr_add_by_offset(const lh_byte_t, source, part);
        address += part;
        bytes -= part;
    }
}
