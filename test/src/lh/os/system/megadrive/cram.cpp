/**
 * @file cram.cpp
 * @brief The Mega Drive's colour memory: the byte address a colour has.
 *
 * Writing the colours themselves is a sequence of writes to the VDP's data
 * port, so it is checked where the VDP is: bench/megadrive/ports.c writes a
 * line of CRAM and reads it back.
 */

#include <gtest/gtest.h>

#include <lh/os/system/megadrive/cram.h>

TEST(megadrive_cram, a_colour_sits_two_bytes_in_for_each_colour_before_it)
{
    EXPECT_EQ(lh_os_system_megadrive_cram_get_address(0U), 0U);
    EXPECT_EQ(lh_os_system_megadrive_cram_get_address(1U), 2U);
    EXPECT_EQ(lh_os_system_megadrive_cram_get_address(15U), 30U);
}

TEST(megadrive_cram, the_second_line_of_cram_starts_after_the_first)
{
    EXPECT_EQ(lh_os_system_megadrive_cram_get_address(LH_OS_SYSTEM_MEGADRIVE_CRAM_LINE_COLORS),
              32U);
    EXPECT_EQ(lh_os_system_megadrive_cram_get_address(63U), 126U);
}
