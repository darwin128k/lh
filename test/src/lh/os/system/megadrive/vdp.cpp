/**
 * @file vdp.cpp
 * @brief The Mega Drive's VDP as its ports: what can be checked without the
 *        ports themselves.
 *
 * Everything else in vdp.c is an access to the VDP's own addresses — a read of
 * the status or the beam counter, a write of a register, a command or a word,
 * a DMA — and only means something against the chip: bench/megadrive/ports.c
 * checks those in an emulator.
 */

#include <gtest/gtest.h>

#include <lh/core/bit/ops.h>
#include <lh/os/system/megadrive/vdp.h>

TEST(megadrive_vdp, a_status_word_says_whether_the_beam_is_in_vblank)
{
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_vblank(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VBLANK));
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_vblank(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VBLANK |
                                                     LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_DMA));
    EXPECT_FALSE(lh_os_system_megadrive_vdp_is_vblank(0U));
    EXPECT_FALSE(lh_os_system_megadrive_vdp_is_vblank(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_DMA));
}

TEST(megadrive_vdp, a_status_word_says_whether_a_dma_is_running)
{
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_dma_busy(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_DMA));
    EXPECT_TRUE(lh_os_system_megadrive_vdp_is_dma_busy(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VBLANK |
                                                       LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_DMA));
    EXPECT_FALSE(lh_os_system_megadrive_vdp_is_dma_busy(0U));
    EXPECT_FALSE(lh_os_system_megadrive_vdp_is_dma_busy(LH_OS_SYSTEM_MEGADRIVE_VDP_STATUS_VBLANK));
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
