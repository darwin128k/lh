/**
 * @file dma.c
 * @brief How many bytes DMA moves from RAM to VRAM in one vertical blank.
 *
 * The first measurement of the Mega Drive backend (docs/design/drawing.md,
 * step 6b): a frame's tiles go to VRAM by DMA in vertical blank, so the
 * budget of one blank decides how many tiles a frame can change.
 *
 * For sizes 512, 1024, ... 16384 bytes, one per frame: wait for the start of
 * vertical blank, read the beam's line, DMA the bytes from a RAM buffer to
 * VRAM, read the line and the status again. A size fits when the beam is still
 * in the vertical blank when the DMA ends — the HV counter, which no read
 * clears; the status word is kept beside it only as a record, since reading it
 * clears the latched vertical-interrupt flag and says nothing about where the
 * beam is. The budget is the largest size before the first that does not fit.
 * The results stay in RAM (`probes`, `probe_count`, `budget`; `volatile`, so
 * link-time optimization keeps them) for a debugger to read (dma.gdb stops at
 * `_halt`); then the screen shows a checkerboard of two tiles, so a person
 * sees the ROM ran.
 */

#include <lh/core/util/ptr.h>
#include <lh/os/system/megadrive/vdp.h>

/** @brief One measured size. */
struct probe
{
    lh_u16_t bytes;
    lh_u16_t hv_before;
    lh_u16_t hv_after;
    lh_u16_t status_after;
};

#define PROBE_STEP 512U
#define PROBE_SOURCE_SIZE 16384U
#define PROBE_COUNT (PROBE_SOURCE_SIZE / PROBE_STEP)

volatile struct probe probes[PROBE_COUNT];
volatile lh_u16_t probe_count;
volatile lh_u16_t budget;
lh_u16_t source[PROBE_SOURCE_SIZE / 2U];

/* Mode 5, 320x224, display and DMA on, interrupts off; planes A at 0xC000,
   B at 0xE000, window 0xF000, sprites 0xD800, H scroll 0xFC00; 64x32 planes;
   auto-increment 2. */
const lh_u8_t vdp_registers[] = {0x04, 0x74, 0x30, 0x3C, 0x07, 0x6C, 0x00, 0x00, 0x00, 0x00,
                                 0xFF, 0x00, 0x81, 0x3F, 0x00, 0x02, 0x01, 0x00, 0x00};

lh_void
measure(lh_void)
{
    /* The budget is the last size before the first that misses: a copy longer
       than a whole frame ends in the next blank and looks as if it fitted. */
    lh_bool_t fits = lh_bool_true;
    for (lh_u16_t n = 0U; n < PROBE_COUNT; ++n)
    {
        const lh_u16_t bytes = lh_cast_static(lh_u16_t, (n + 1U) * PROBE_STEP);
        lh_os_system_megadrive_vdp_wait_vblank_start();
        volatile struct probe *p = lh_addr_of(probes[n]);
        p->bytes = bytes;
        p->hv_before = lh_os_system_megadrive_vdp_get_hv_counter();
        lh_os_system_megadrive_vdp_dma_to_vram(source, 0x0000U,
                                               lh_cast_static(lh_u16_t, bytes / 2U));
        p->hv_after = lh_os_system_megadrive_vdp_get_hv_counter();
        p->status_after = lh_os_system_megadrive_vdp_get_status();
        probe_count = lh_cast_static(lh_u16_t, n + 1U);
        fits = fits && lh_os_system_megadrive_vdp_is_beam_in_vblank(p->hv_after);
        if (fits)
        {
            budget = bytes;
        }
    }
}

lh_void
show_checkerboard(lh_void)
{
    /* Colours 0 black, 1 white, 2 red (CRAM is 0BGR, 3 bits each). */
    lh_os_system_megadrive_vdp_write_command(lh_os_system_megadrive_vdp_get_cram_write_command(0U));
    lh_os_system_megadrive_vdp_write_data(0x0000U);
    lh_os_system_megadrive_vdp_write_data(0x0EEEU);
    lh_os_system_megadrive_vdp_write_data(0x000EU);

    /* Tile 0 empty, tile 1 a white frame, tile 2 solid red. */
    lh_os_system_megadrive_vdp_write_command(lh_os_system_megadrive_vdp_get_vram_write_command(0U));
    for (lh_u16_t i = 0U; i < 16U; ++i)
    {
        lh_os_system_megadrive_vdp_write_data(0x0000U);
    }
    for (lh_u16_t row = 0U; row < 8U; ++row)
    {
        const lh_bool_t edge = row == 0U || row == 7U;
        lh_os_system_megadrive_vdp_write_data(edge ? 0x1111U : 0x1000U);
        lh_os_system_megadrive_vdp_write_data(edge ? 0x1111U : 0x0001U);
    }
    for (lh_u16_t i = 0U; i < 16U; ++i)
    {
        lh_os_system_megadrive_vdp_write_data(0x2222U);
    }

    lh_os_system_megadrive_vdp_write_command(
        lh_os_system_megadrive_vdp_get_vram_write_command(0xC000U));
    for (lh_u16_t y = 0U; y < 32U; ++y)
    {
        for (lh_u16_t x = 0U; x < 64U; ++x)
        {
            const lh_bool_t visible = x < 40U && y < 28U;
            lh_os_system_megadrive_vdp_write_data(
                visible ? lh_cast_static(lh_u16_t, 1U + ((x + y) & 1U)) : 0U);
        }
    }
}

int
main(lh_void)
{
    (lh_void) lh_os_system_megadrive_vdp_get_status();
    for (lh_u8_t i = 0U; i < sizeof(vdp_registers); ++i)
    {
        lh_os_system_megadrive_vdp_set_register(i, vdp_registers[i]);
    }
    for (lh_u16_t i = 0U; i < PROBE_SOURCE_SIZE / 2U; ++i)
    {
        source[i] = i;
    }
    measure();
    show_checkerboard();
    /* Back in crt0.s, which stops at _halt: a debugger breaks there. */
    return 0;
}
