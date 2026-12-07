/**
 * @file vdp.h
 * @brief The Mega Drive's video chip (VDP) as its ports: registers, commands,
 *        data, status, the beam counter and DMA from 68000 memory.
 *
 * This is the platform's own layer (AGENTS.md, section 0.2): every call is
 * one access to the VDP as the hardware defines it, with no LH policy. The
 * Mega Drive backend of `lh/core/draw` is built on top of it.
 *
 * The VDP has three memories behind one data port: VRAM (64 KB: tiles,
 * plane maps, sprites), CRAM (64 colours, 9 bits each) and VSRAM (vertical
 * scroll). A command written to the control port selects one of them and
 * an address; data written after it goes there, the address stepping by
 * register 15 (auto-increment) after each word.
 *
 * DMA from 68000 memory halts the 68000 until the transfer ends. It is fast
 * only while the display is off or in vertical blank, which is why a frame's
 * uploads go there.
 */

#ifndef LH_SRC_OS_SYSTEM_MEGADRIVE_VDP_H
#define LH_SRC_OS_SYSTEM_MEGADRIVE_VDP_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

/** @brief Address of the data port (16-bit). */
#define LH_OS_SYSTEM_MEGADRIVE_VDP_DATA_PORT 0xC00000UL

/** @brief Address of the control port (16-bit): commands, registers, status. */
#define LH_OS_SYSTEM_MEGADRIVE_VDP_CONTROL_PORT 0xC00004UL

/** @brief Address of the H/V counter (16-bit): beam line high, pixel low. */
#define LH_OS_SYSTEM_MEGADRIVE_VDP_HV_COUNTER_PORT 0xC00008UL

/** @brief Status bit: the beam is in vertical blank. */
#define LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VBLANK lh_bit_mask(3)

/** @brief Status bit: a DMA is in progress. */
#define LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_DMA lh_bit_mask(1)

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Read the status word from the control port. */
lh_u16_t lh_os_system_megadrive_vdp_get_status(lh_void);

/** @brief Read the H/V counter: the beam's line in the high byte. */
lh_u16_t lh_os_system_megadrive_vdp_get_hv_counter(lh_void);

/** @brief True when @p status says the beam is in vertical blank. */
lh_bool_t
lh_os_system_megadrive_vdp_is_vblank(lh_u16_t status);

/** @brief True when @p status says a DMA is in progress. */
lh_bool_t
lh_os_system_megadrive_vdp_is_dma_busy(lh_u16_t status);

/**
 * @brief Set register @p index (`0..23`) to @p value.
 *
 * One write of `0x8000 | index << 8 | value` to the control port.
 */
lh_void
lh_os_system_megadrive_vdp_set_register(lh_u8_t index, lh_u8_t value);

/**
 * @brief Write a 32-bit command to the control port, high word first.
 *
 * Build it with ::lh_os_system_megadrive_vdp_get_vram_write_command and its
 * neighbours.
 */
lh_void
lh_os_system_megadrive_vdp_write_command(lh_u32_t command);

/** @brief Write one word to the data port, at the address the last command chose. */
lh_void
lh_os_system_megadrive_vdp_write_data(lh_u16_t value);

/**
 * @brief Read one word from the data port, at the address the last command
 *        chose (a read command: ::lh_os_system_megadrive_vdp_get_vram_read_command).
 */
lh_u16_t lh_os_system_megadrive_vdp_read_data(lh_void);

/**
 * @brief The command that selects VRAM @p address (`0..0xFFFF`, even) for
 *        reading: code `0b0000`, only the address in both words.
 *
 * What a host reads back what it sent with, to check it (a bench, a test on
 * the console).
 */
lh_u32_t
lh_os_system_megadrive_vdp_get_vram_read_command(lh_u16_t address);

/**
 * @brief The command that selects VRAM @p address (`0..0xFFFF`, even) for
 *        writing: code `0b0001` split over both words.
 */
lh_u32_t
lh_os_system_megadrive_vdp_get_vram_write_command(lh_u16_t address);

/** @brief The command that selects CRAM @p address (`0..0x7F`, even) for writing. */
lh_u32_t
lh_os_system_megadrive_vdp_get_cram_write_command(lh_u16_t address);

/**
 * @brief The command that selects CRAM @p address (`0..0x7F`, even) for
 *        reading: code `0b1000`, the read side of
 *        ::lh_os_system_megadrive_vdp_get_cram_write_command.
 *
 * What a host reads back the colours it wrote with, to check them (a bench, a
 * test on the console).
 */
lh_u32_t
lh_os_system_megadrive_vdp_get_cram_read_command(lh_u16_t address);

/**
 * @brief The command that makes the data port write VSRAM (vertical scroll)
 *        from @p address on.
 *
 * @param address A byte address in VSRAM (80 bytes; two per column pair).
 * @return The two words of the command, the first in the high half.
 */
lh_u32_t
lh_os_system_megadrive_vdp_get_vsram_write_command(lh_u16_t address);

/** @brief Wait until a vertical blank starts: not in it, then in it. */
lh_void lh_os_system_megadrive_vdp_wait_vblank_start(lh_void);

/**
 * @brief Copy @p words 16-bit words from 68000 memory at @p source to VRAM
 *        @p address by DMA.
 *
 * The 68000 is halted until the copy ends. DMA must be enabled (register 1,
 * bit 4). @p source is even, in ROM or RAM, and the copy must not cross a
 * 128 KB boundary of the source (the VDP wraps there). @p words is at least
 * 1; `0` means 65536 to the VDP.
 */
lh_void
lh_os_system_megadrive_vdp_dma_to_vram(const lh_void *source, lh_u16_t address, lh_u16_t words);

LH_COMPILER_EXTERN_C_END

#endif /* LH_SRC_OS_SYSTEM_MEGADRIVE_VDP_H */
