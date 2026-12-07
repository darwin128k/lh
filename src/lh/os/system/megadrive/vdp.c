/**
 * @file vdp.c
 * @brief The Mega Drive's video chip (VDP) as its ports.
 */

#include <lh/os/system/megadrive/vdp.h>

#include <lh/core/util/ptr.h>

/** @brief The DMA bit (CD5) in the low word of a command. */
#define LH_OS_SYSTEM_MEGADRIVE_VDP_COMMAND_DMA lh_bit_mask(7)

lh_u16_t
lh_os_system_megadrive_vdp_get_status(lh_void)
{
    return *lh_addr_to_ptr(volatile lh_u16_t, LH_OS_SYSTEM_MEGADRIVE_VDP_CONTROL_PORT);
}

lh_u16_t
lh_os_system_megadrive_vdp_get_hv_counter(lh_void)
{
    return *lh_addr_to_ptr(volatile lh_u16_t, LH_OS_SYSTEM_MEGADRIVE_VDP_HV_COUNTER_PORT);
}

lh_bool_t
lh_os_system_megadrive_vdp_is_vblank(lh_u16_t status)
{
    return lh_math_ne(lh_bit_and(status, LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VBLANK), 0U);
}

lh_bool_t
lh_os_system_megadrive_vdp_is_dma_busy(lh_u16_t status)
{
    return lh_math_ne(lh_bit_and(status, LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_DMA), 0U);
}

lh_void
lh_os_system_megadrive_vdp_set_register(lh_u8_t index, lh_u8_t value)
{
    *lh_addr_to_ptr(volatile lh_u16_t, LH_OS_SYSTEM_MEGADRIVE_VDP_CONTROL_PORT) =
        lh_cast_static(lh_u16_t, lh_bit_or(0x8000U, lh_bit_or(lh_bit_shl(index, 8), value)));
}

lh_void
lh_os_system_megadrive_vdp_write_command(lh_u32_t command)
{
    volatile lh_u16_t *port =
        lh_addr_to_ptr(volatile lh_u16_t, LH_OS_SYSTEM_MEGADRIVE_VDP_CONTROL_PORT);
    *port = lh_cast_static(lh_u16_t, lh_bit_shr(command, 16));
    *port = lh_cast_static(lh_u16_t, command);
}

lh_void
lh_os_system_megadrive_vdp_write_data(lh_u16_t value)
{
    *lh_addr_to_ptr(volatile lh_u16_t, LH_OS_SYSTEM_MEGADRIVE_VDP_DATA_PORT) = value;
}

lh_u16_t
lh_os_system_megadrive_vdp_read_data(lh_void)
{
    return *lh_addr_to_ptr(volatile lh_u16_t, LH_OS_SYSTEM_MEGADRIVE_VDP_DATA_PORT);
}

lh_u32_t
lh_os_system_megadrive_vdp_get_vram_read_command(lh_u16_t address)
{
    const lh_u32_t high = lh_bit_and(address, 0x3FFFU);
    return lh_bit_or(lh_bit_shl(high, 16), lh_bit_shr(address, 14));
}

lh_u32_t
lh_os_system_megadrive_vdp_get_vram_write_command(lh_u16_t address)
{
    const lh_u32_t high = lh_bit_or(0x4000U, lh_bit_and(address, 0x3FFFU));
    return lh_bit_or(lh_bit_shl(high, 16), lh_bit_shr(address, 14));
}

lh_u32_t
lh_os_system_megadrive_vdp_get_cram_write_command(lh_u16_t address)
{
    const lh_u32_t high = lh_bit_or(0xC000U, lh_bit_and(address, 0x3FFFU));
    return lh_bit_or(lh_bit_shl(high, 16), lh_bit_shr(address, 14));
}

lh_u32_t
lh_os_system_megadrive_vdp_get_cram_read_command(lh_u16_t address)
{
    const lh_u32_t high = lh_bit_and(address, 0x3FFFU);
    return lh_bit_or(lh_bit_shl(high, 16), lh_bit_or(0x0020U, lh_bit_shr(address, 14)));
}

lh_u32_t
lh_os_system_megadrive_vdp_get_vsram_write_command(lh_u16_t address)
{
    const lh_u32_t high = lh_bit_or(0x4000U, lh_bit_and(address, 0x3FFFU));
    return lh_bit_or(lh_bit_shl(high, 16), lh_bit_or(0x0010U, lh_bit_shr(address, 14)));
}

lh_void
lh_os_system_megadrive_vdp_wait_vblank_start(lh_void)
{
    while (lh_os_system_megadrive_vdp_is_vblank(lh_os_system_megadrive_vdp_get_status()))
    {
    }
    while (!lh_os_system_megadrive_vdp_is_vblank(lh_os_system_megadrive_vdp_get_status()))
    {
    }
}

lh_void
lh_os_system_megadrive_vdp_dma_to_vram(const lh_void *source, lh_u16_t address, lh_u16_t words)
{
    /* The source is given in words; register 23 holds its top 7 bits, its bit 7
       clear meaning "from 68000 memory". */
    const lh_u32_t from = lh_bit_shr(lh_ptr_to_uaddr(source), 1);
    lh_os_system_megadrive_vdp_set_register(19U, lh_cast_static(lh_u8_t, words));
    lh_os_system_megadrive_vdp_set_register(20U, lh_cast_static(lh_u8_t, lh_bit_shr(words, 8)));
    lh_os_system_megadrive_vdp_set_register(21U, lh_cast_static(lh_u8_t, from));
    lh_os_system_megadrive_vdp_set_register(22U, lh_cast_static(lh_u8_t, lh_bit_shr(from, 8)));
    lh_os_system_megadrive_vdp_set_register(
        23U, lh_cast_static(lh_u8_t, lh_bit_and(lh_bit_shr(from, 16), 0x7FU)));
    lh_os_system_megadrive_vdp_write_command(
        lh_bit_or(lh_os_system_megadrive_vdp_get_vram_write_command(address),
                  LH_OS_SYSTEM_MEGADRIVE_VDP_COMMAND_DMA));
}
