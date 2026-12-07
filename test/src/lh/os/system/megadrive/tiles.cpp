/**
 * @file tiles.cpp
 * @brief The Mega Drive's 4-bit tile: the byte a solid tile is made of.
 */

#include <gtest/gtest.h>

#include <lh/os/system/megadrive/tiles.h>

TEST(megadrive_tiles, a_solid_tile_is_one_byte_repeated)
{
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_pair(0x0U), 0x00u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_pair(0x3U), 0x33u);
    EXPECT_EQ(lh_os_system_megadrive_tiles_get_pair(0xFU), 0xFFu);
}

TEST(megadrive_tiles, a_tile_is_eight_pixels_and_thirty_two_bytes)
{
    EXPECT_EQ(LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_SIZE, 8);
    EXPECT_EQ(LH_OS_SYSTEM_MEGADRIVE_TILES_TILE_PACKED_SIZE, 32u);
}
