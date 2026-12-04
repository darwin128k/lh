/**
 * @file upload.cpp
 * @brief An upload to the Mega Drive's video RAM: the budget of a blank and
 *        the bytes used in it.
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
