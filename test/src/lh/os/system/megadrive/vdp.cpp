/**
 * @file vdp.cpp
 * @brief The Mega Drive's VDP as its ports: what can be checked without the
 *        ports themselves.
 *
 * The bricks that are a pure function of a word — the two status predicates and
 * the three that read the beam's position out of an HV word — are checked
 * here. Everything else in vdp.c is an access to the VDP's own addresses — a
 * read of the status or the beam counter, a write of a register, a command or
 * a word, a DMA — and only means something against the chip:
 * bench/megadrive/ports.c checks those in an emulator.
 */

#include <gtest/gtest.h>

#include <lh/core/bit/ops.h>
#include <lh/os/system/megadrive/vdp.h>

TEST(megadrive_vdp, a_status_word_says_whether_the_vertical_interrupt_flag_is_latched)
{
    EXPECT_TRUE(
        lh_os_system_megadrive_vdp_is_vint_flag_set(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VINT));
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_vint_flag_set(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VINT |
                                                            LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_DMA));
    EXPECT_FALSE(lh_os_system_megadrive_vdp_is_vint_flag_set(0U));
    EXPECT_FALSE(
        lh_os_system_megadrive_vdp_is_vint_flag_set(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_DMA));
}

TEST(megadrive_vdp, a_status_word_says_whether_a_dma_is_running)
{
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_dma_busy(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_DMA));
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_dma_busy(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VINT |
                                                       LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_DMA));
    EXPECT_FALSE(lh_os_system_megadrive_vdp_is_dma_busy(0U));
    EXPECT_FALSE(lh_os_system_megadrive_vdp_is_dma_busy(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VINT));
}

TEST(megadrive_vdp, the_beam_line_counts_the_v_counter_through_its_jump)
{
    /* The active display: the V counter is the line. */
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_beam_line(0x0000U), 0U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_beam_line(0xDF00U), 223U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_beam_line(0xE400U), 228U);
    /* Here the counter jumps back to 0xE5. The values 0xE5..0xEA appear twice
       in a frame — lines 229..234 and lines 235..240 — and the brick reports
       the second, later one. */
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_beam_line(0xE500U), 235U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_beam_line(0xEA00U), 240U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_beam_line(0xEB00U), 241U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_beam_line(0xFF00U), 261U);
    /* The H counter in the low byte does not count. */
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_beam_line(0xEAABU), 240U);
}

TEST(megadrive_vdp, the_beam_is_in_the_vertical_blank_from_line_224_to_261)
{
    EXPECT_FALSE(lh_os_system_megadrive_vdp_is_beam_in_vblank(0x0000U));
    EXPECT_FALSE(lh_os_system_megadrive_vdp_is_beam_in_vblank(0xDF00U));
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_beam_in_vblank(0xE000U));
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_beam_in_vblank(0xE400U));
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_beam_in_vblank(0xE500U));
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_beam_in_vblank(0xEA00U));
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_beam_in_vblank(0xFF00U));
}

TEST(megadrive_vdp, the_vblank_phase_counts_lines_from_the_start_of_the_blank)
{
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vblank_phase(0xE000U), 0U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vblank_phase(0xE400U), 4U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vblank_phase(0xE500U), 11U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vblank_phase(0xEA00U), 16U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vblank_phase(0xFF00U), 37U);
    /* The first line of the active display is 38 lines after the blank began. */
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vblank_phase(0x0000U), 38U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vblank_phase(0xDF00U), 261U);
}

TEST(megadrive_vdp, the_blank_is_every_v_counter_value_from_0xe0_up)
{
    for (lh_u32_t v = 0U; v <= 0xFFU; ++v)
    {
        /* 0xEB..0xE4 never appear on the wire; skip them. */
        if (v > 0xEAU && v < 0xE5U)
        {
            continue;
        }
        const lh_u16_t hv = lh_cast_static(lh_u16_t, v << 8);
        const lh_bool_t blank = lh_cast_static(lh_bool_t, v >= 0xE0U);
        EXPECT_EQ(lh_os_system_megadrive_vdp_is_beam_in_vblank(hv), blank);
        EXPECT_EQ(lh_cast_static(lh_bool_t, lh_os_system_megadrive_vdp_get_vblank_phase(hv) <
                                                LH_OS_SYSTEM_MEGADRIVE_VDP_VBLANK_LINES),
                  blank);
    }
}

TEST(megadrive_vdp, a_command_carries_the_address_in_both_words)
{
    /* 0xAC80: bits 13-0 in the first word, bits 15-14 in the second. */
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vram_read_command(0xAC80U), 0x2C800002U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vram_write_command(0xAC80U), 0x6C800002U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vsram_write_command(0xAC80U), 0x6C800012U);
}

TEST(megadrive_vdp, a_command_at_the_start_of_a_memory_has_only_its_code)
{
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vram_read_command(0U), 0x00000000U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vram_write_command(0U), 0x40000000U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_vsram_write_command(0U), 0x40000010U);
}

TEST(megadrive_vdp, a_cram_command_names_the_byte_address_of_the_colour)
{
    /* 0x20 is the byte address of colour 16: the first of the second line. */
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_cram_write_command(0x20U), 0xC0200000U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_cram_read_command(0x20U), 0x00200020U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_cram_write_command(0U), 0xC0000000U);
    EXPECT_EQ(lh_os_system_megadrive_vdp_get_cram_read_command(0U), 0x00000020U);
}
