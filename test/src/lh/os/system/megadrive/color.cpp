/**
 * @file color.cpp
 * @brief LH's colours as the Mega Drive's CRAM words.
 */

#include <gtest/gtest.h>

#include <lh/os/system/megadrive/color.h>

TEST(megadrive_color, the_top_three_bits_of_each_channel)
{
    EXPECT_EQ(lh_os_system_megadrive_color_to_cram(0x000000FFU), 0x0000u);
    EXPECT_EQ(lh_os_system_megadrive_color_to_cram(0xFFFFFFFFU), 0x0EEEu);
    EXPECT_EQ(lh_os_system_megadrive_color_to_cram(0xFF0000FFU), 0x000Eu);
    EXPECT_EQ(lh_os_system_megadrive_color_to_cram(0x00FF0000U), 0x00E0u); /* alpha dropped */
    EXPECT_EQ(lh_os_system_megadrive_color_to_cram(0x0000FFFFU), 0x0E00u);
    EXPECT_EQ(lh_os_system_megadrive_color_to_cram(0x1F3F5F00U), 0x0420u); /* 0, 1, 2 */
}
