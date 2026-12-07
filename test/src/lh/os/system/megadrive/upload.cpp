/**
 * @file upload.cpp
 * @brief An upload to the Mega Drive's video RAM: the budget of a blank, the
 *        bytes used in it, and how a transfer is cut into parts of the budget.
 *
 * What an upload does with the ports — waiting for a vertical blank, the DMA
 * itself — is checked where the VDP is: bench/megadrive/ports.c.
 */

#include <gtest/gtest.h>

#include <lh/os/system/megadrive/upload.h>

TEST(megadrive_upload, a_new_upload_has_a_budget_and_nothing_sent)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    EXPECT_EQ(lh_os_system_megadrive_upload_get_budget(&upload), 7168u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_used(&upload), 0u);
}

TEST(megadrive_upload, the_budget_and_the_bytes_used_are_the_hosts)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);
    lh_os_system_megadrive_upload_set_budget(&upload, 4096U);
    lh_os_system_megadrive_upload_set_used(&upload, 2048U);

    EXPECT_EQ(lh_os_system_megadrive_upload_get_budget(&upload), 4096u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_used(&upload), 2048u);
}

TEST(megadrive_upload, a_transfer_is_cut_into_parts_of_the_budget)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    EXPECT_EQ(lh_os_system_megadrive_upload_get_part(&upload, 512U), 512u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_part(&upload, 7168U), 7168u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_part(&upload, 20000U), 7168u);
}

TEST(megadrive_upload, a_blank_takes_what_is_left_of_its_budget)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);
    EXPECT_TRUE(lh_os_system_megadrive_upload_has_room(&upload, 7168U));
    EXPECT_FALSE(lh_os_system_megadrive_upload_has_room(&upload, 7169U));

    lh_os_system_megadrive_upload_set_used(&upload, 4096U);
    EXPECT_TRUE(lh_os_system_megadrive_upload_has_room(&upload, 3072U));
    EXPECT_FALSE(lh_os_system_megadrive_upload_has_room(&upload, 3073U));
    EXPECT_TRUE(lh_os_system_megadrive_upload_has_room(&upload, 0U));
}

TEST(megadrive_upload, a_blank_that_is_over_its_budget_has_room_for_nothing)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);
    lh_os_system_megadrive_upload_set_used(&upload, 8000U);

    EXPECT_FALSE(lh_os_system_megadrive_upload_has_room(&upload, 0U));
    EXPECT_FALSE(lh_os_system_megadrive_upload_has_room(&upload, 2U));
}
