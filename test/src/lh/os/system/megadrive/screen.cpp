/**
 * @file screen.cpp
 * @brief The tile every cell of the Mega Drive's screen shows, in both orders.
 */

#include <gtest/gtest.h>

#include <lh/os/system/megadrive/screen.h>

TEST(megadrive_screen, by_columns_a_column_is_one_run)
{
    const lh_os_system_megadrive_tiles_order_t order = lh_os_system_megadrive_tiles_order_columns;
    EXPECT_EQ(lh_os_system_megadrive_screen_get_tile_index(order, 0U, 0U), 0u);
    EXPECT_EQ(lh_os_system_megadrive_screen_get_tile_index(order, 0U, 27U), 27u);
    EXPECT_EQ(lh_os_system_megadrive_screen_get_tile_index(order, 1U, 0U), 28u);
    EXPECT_EQ(lh_os_system_megadrive_screen_get_tile_index(order, 39U, 27U), 1119u);
    EXPECT_EQ(lh_os_system_megadrive_screen_get_tile_address(order, 1U, 2U), 30u * 32u);
}

TEST(megadrive_screen, by_rows_a_row_is_one_run)
{
    const lh_os_system_megadrive_tiles_order_t order = lh_os_system_megadrive_tiles_order_rows;
    EXPECT_EQ(lh_os_system_megadrive_screen_get_tile_index(order, 39U, 0U), 39u);
    EXPECT_EQ(lh_os_system_megadrive_screen_get_tile_index(order, 0U, 1U), 40u);
    EXPECT_EQ(lh_os_system_megadrive_screen_get_tile_index(order, 39U, 27U), 1119u);
    EXPECT_EQ(lh_os_system_megadrive_screen_get_tile_address(order, 1U, 2U), 81u * 32u);
}
