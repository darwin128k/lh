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
 *
 * Where the beam is, is answered by the HV counter alone
 * (::lh_os_system_megadrive_vdp_get_hv_counter and the bricks that read an HV
 * word below): it is real time, and reading it changes nothing. Status bit 3
 * is not a beam position — see ::LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VINT.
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

/**
 * @brief Status bit 3: the latched vertical-interrupt flag.
 *
 * The VDP sets it when the vertical blank starts — the moment it raises the
 * level-6 interrupt — and **clears it when the status register is read**. It
 * is a latch for the interrupt, not a level that says where the beam is: a
 * host that reads the status port anywhere inside a blank sees it clear from
 * then on, whatever the beam does next. Code that needs to know whether the
 * beam is in a blank must ask ::lh_os_system_megadrive_vdp_is_beam_in_vblank,
 * which no read clears.
 *
 * BlastEm 0.6.3.4 does not clear it on a read — measured: still set two lines
 * into a blank, after the reads a wait for the blank's start makes. Anything
 * that treats this bit as "the beam is in vertical blank" is therefore
 * verified on the emulator only, and misbehaves on hardware.
 */
#define LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VINT lh_bit_mask(3)

/** @brief Status bit: a DMA is in progress. */
#define LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_DMA lh_bit_mask(1)

/**
 * @brief Lines in one NTSC frame of mode 5 (H40): 224 of active display and
 *        38 of vertical blank.
 */
#define LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME 262U

/**
 * @brief The first line of the vertical blank, as
 *        ::lh_os_system_megadrive_vdp_get_beam_line counts lines.
 */
#define LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_START_LINE 224U

/** @brief How many lines the vertical blank lasts. */
#define LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES 38U

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Read the status word from the control port. */
lh_u16_t lh_os_system_megadrive_vdp_get_status(lh_void);

/** @brief Read the H/V counter: the beam's line in the high byte. */
lh_u16_t lh_os_system_megadrive_vdp_get_hv_counter(lh_void);

/**
 * @brief True when @p status holds the latched vertical-interrupt flag
 *        (::LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VINT).
 *
 * What the flag says is "a vertical blank started and the status port has not
 * been read since", never "the beam is in a blank": reading the status port
 * clears it. For the beam's position use
 * ::lh_os_system_megadrive_vdp_is_beam_in_vblank.
 *
 * @param status A word as ::lh_os_system_megadrive_vdp_get_status returns it.
 * @return `lh_bool_true` when bit 3 of @p status is set.
 */
lh_bool_t
lh_os_system_megadrive_vdp_is_vint_flag_set(lh_u16_t status);

/** @brief True when @p status says a DMA is in progress. */
lh_bool_t
lh_os_system_megadrive_vdp_is_dma_busy(lh_u16_t status);

/**
 * @brief The beam's line in the frame for the HV word @p hv: `0` is the first
 *        line of the active display, `223` its last, `224` the first line of
 *        the vertical blank and `261` the blank's last.
 *
 * The V counter in the high byte of @p hv is not linear: it counts `0x00` up
 * to `0xEA` (235 lines), then jumps back to `0xE5` and counts up to `0xFF`
 * (27 lines), which is 262 lines in all — the values `0xEB`..`0xE4` never
 * appear. This brick undoes the jump, so that the lines of a frame count up
 * by one and a difference of lines is a difference of time, with the one
 * exception below. The low byte of @p hv (the H counter) is not used.
 *
 * The counter repeats itself: `0xE5`..`0xEA` are six lines that come twice in
 * a frame, at lines 229..234 and again at lines 235..240. One HV word cannot
 * tell the two apart, and this brick reports the second, later one — so a
 * sample taken during the first pass reads six lines late, and the line never
 * reads as 229..234. Both passes are inside the vertical blank, so
 * ::lh_os_system_megadrive_vdp_is_beam_in_vblank is exact whatever the pass.
 *
 * Pure: it reads no port and keeps no state, so it is checked on the machine
 * this repository is developed on (test/src/lh/os/system/megadrive/vdp.cpp)
 * and may be called with any word.
 *
 * @param hv A word as ::lh_os_system_megadrive_vdp_get_hv_counter returns it.
 * @return The beam's line in the frame, `0..261`.
 */
lh_u32_t
lh_os_system_megadrive_vdp_get_beam_line(lh_u16_t hv);

/**
 * @brief Whether the beam is in the vertical blank at the HV word @p hv.
 *
 * The read-safe answer to "is the beam in a blank": the beam's line
 * (::lh_os_system_megadrive_vdp_get_beam_line) against
 * ::LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_START_LINE. Nothing clears it, so a
 * caller may ask as often as it likes, and a host that has already read the
 * status port gets the same answer as one that has not.
 *
 * Pure, like the brick it is built on: no port, no state, checked on the host.
 *
 * @param hv A word as ::lh_os_system_megadrive_vdp_get_hv_counter returns it.
 * @return `lh_bool_true` when the beam is in the vertical blank;
 *         `lh_bool_false` when it is in the active display.
 */
lh_bool_t
lh_os_system_megadrive_vdp_is_beam_in_vblank(lh_u16_t hv);

/**
 * @brief The beam's line counted from the start of the vertical blank for the
 *        HV word @p hv: `0` is the blank's first line, `37` its last, `38` the
 *        first line of the active display and `261` the display's last.
 *
 * What a measurement of scanlines wants beside a frame counter that the
 * blank's interrupt keeps: the counter steps at the start of a blank, so
 * `frame_count * ::LH_OS_SYSTEM_MEGADRIVE_VDP_LINES_PER_FRAME + phase` grows
 * with time across the frame boundary. The one place it does not grow is the
 * repeat in the V counter that ::lh_os_system_megadrive_vdp_get_beam_line
 * describes: `0xEA` reads as 16 and the `0xE5` after it as 11. Both are inside
 * the blank, and a sample taken in the six lines before that reads six lines
 * late.
 *
 * Pure, like the brick it is built on: no port, no state, checked on the host.
 *
 * @param hv A word as ::lh_os_system_megadrive_vdp_get_hv_counter returns it.
 * @return The beam's line from the start of the vertical blank, `0..261`.
 */
lh_u32_t
lh_os_system_megadrive_vdp_get_vblank_phase(lh_u16_t hv);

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

/**
 * @brief Wait until a vertical blank starts: leave the blank the beam is in,
 *        then enter the next one.
 *
 * The beam's position comes from the HV counter, so the wait means the same
 * thing whatever was read before it: a host that has already read the status
 * port in this blank — and so has cleared the latched vertical-interrupt flag
 * — still waits for the next blank's start, and a host that has not, does not
 * wait for one that has already begun.
 *
 * Returns a few cycles into the blank's first line. It never returns: the
 * beam always leaves a blank and always enters the next one.
 */
lh_void lh_os_system_megadrive_vdp_wait_vblank_start(lh_void);

/**
 * @brief Wait until the vertical blank has run @p phase lines: the beam's
 *        line counted from the start of the blank is @p phase or more.
 *
 * The wait reads the HV counter, which no read clears, so it means the same
 * thing whatever was read before it. It returns at once when the blank has
 * already run @p phase lines, and at once when the beam is in the active
 * display — whose lines count from the start of the blank too
 * (::lh_os_system_megadrive_vdp_get_vblank_phase), so it is past every phase a
 * blank has. It never returns while the beam is inside a blank that has not
 * run @p phase lines yet.
 *
 * @param phase Lines of the blank to wait for, `0..261`; `0` waits for
 *              nothing.
 */
lh_void
lh_os_system_megadrive_vdp_wait_vblank_phase(lh_u32_t phase);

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
