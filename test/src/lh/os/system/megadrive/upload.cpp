/**
 * @file upload.cpp
 * @brief An upload to the Mega Drive's video RAM: the budget of a blank, the
 *        bytes used in it, which blank they belong to, how a transfer is cut
 *        into parts of what a blank takes from its first line, and whether a
 *        run fits in the lines the blank has left.
 *
 * What an upload does with the ports — waiting for a vertical blank, the DMA
 * itself — is checked where the VDP is: bench/megadrive/ports.c.
 */

#include <gtest/gtest.h>

#include <lh/core/size/limits.h>
#include <lh/expect/death.h>
#include <lh/os/system/megadrive/frame.h>
#include <lh/os/system/megadrive/upload.h>

/* The frame counter's read, as a host sees it. frame.c writes the 68000's
   status register in assembly and does not compile on a host, and the upload's
   reserve reads the count to tell one blank from the next. Nothing here reaches
   that read — the one test that calls reserve fails its check before the first
   read of a port — and it is here so that upload.c links. */
lh_u32_t
lh_os_system_megadrive_frame_get_count(lh_void)
{
    return 0U;
}

TEST(megadrive_upload, a_new_upload_has_a_budget_and_nothing_sent)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    EXPECT_EQ(lh_os_system_megadrive_upload_get_budget(&upload), 7168u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_used(&upload), 0u);
}

TEST(megadrive_upload, a_new_upload_counts_no_blank)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    EXPECT_EQ(lh_os_system_megadrive_upload_get_blank(&upload),
              LH_OS_SYSTEM_MEGADRIVE_UPLOAD_BLANK_NONE);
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

TEST(megadrive_upload, the_blank_the_bytes_belong_to_is_the_hosts)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);
    lh_os_system_megadrive_upload_set_blank(&upload, 42U);

    EXPECT_EQ(lh_os_system_megadrive_upload_get_blank(&upload), 42u);
}

TEST(megadrive_upload, a_transfer_is_cut_into_parts_a_blank_takes_from_its_first_line)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    EXPECT_EQ(lh_os_system_megadrive_upload_get_part(&upload, 512U), 512u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_part(&upload, 6224U), 6224u);
    /* A whole budget takes the whole blank and five lines of it are kept
       back, so the part is what the 33 lines that are left take. */
    EXPECT_EQ(lh_os_system_megadrive_upload_get_part(&upload, 7168U), 6224u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_part(&upload, 20000U), 6224u);
}

TEST(megadrive_upload, a_blank_takes_6224_bytes_from_its_first_line)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    EXPECT_EQ(lh_os_system_megadrive_upload_get_blank_run(&upload), 6224u);
    /* The run and the rule agree at the boundary: 33 lines of the budget are
       236544 bytes of line, and 6224 * 38 is 236512 while 6225 * 38 is
       236550. */
    EXPECT_TRUE(lh_os_system_megadrive_upload_has_room_in_lines(&upload, 6224U, 33U));
    EXPECT_FALSE(lh_os_system_megadrive_upload_has_room_in_lines(&upload, 6225U, 33U));
}

TEST(megadrive_upload, a_transfer_larger_than_a_blank_goes_in_runs_of_6224)
{
    lh_os_system_megadrive_upload_t upload;
    lh_usize_t bytes = 21504U;
    lh_usize_t parts = 0U;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    /* Three budgets' worth of bytes: four runs, the last one of what is
       left. */
    while (bytes > 0U)
    {
        const lh_usize_t part = lh_os_system_megadrive_upload_get_part(&upload, bytes);
        EXPECT_LE(part, 6224u);
        bytes -= part;
        ++parts;
    }
    EXPECT_EQ(parts, 4u);
}

TEST(megadrive_upload, a_budget_that_does_not_fit_in_lh_usize_t_takes_no_run)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, LH_USIZE_T_MAX);

    EXPECT_EQ(lh_os_system_megadrive_upload_get_blank_run(&upload), 0u);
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

TEST(megadrive_upload, a_blank_keeps_five_lines_back)
{
    EXPECT_EQ(lh_os_system_megadrive_upload_get_lines_left(0U), 33u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_lines_left(11U), 22u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_lines_left(32U), 1u);
    /* The margin and the phase together have used the blank up. */
    EXPECT_EQ(lh_os_system_megadrive_upload_get_lines_left(33U), 0u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_lines_left(37U), 0u);
    /* The active display counts from the start of the blank too. */
    EXPECT_EQ(lh_os_system_megadrive_upload_get_lines_left(38U), 0u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_lines_left(261U), 0u);
}

TEST(megadrive_upload, a_run_that_ends_before_the_blank_does_has_room_in_its_lines)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    /* 4096 bytes of a plane's map take 22 lines: 4096 * 38 = 155648 bytes of
       line, and 22 lines of the budget are 157696. */
    EXPECT_TRUE(lh_os_system_megadrive_upload_has_room_in_lines(&upload, 4096U, 22U));
    EXPECT_FALSE(lh_os_system_megadrive_upload_has_room_in_lines(&upload, 4096U, 21U));
    EXPECT_TRUE(lh_os_system_megadrive_upload_has_room_in_lines(&upload, 0U, 0U));
}

TEST(megadrive_upload, a_whole_budget_does_not_fit_in_what_is_left_of_a_blank)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    /* A whole budget takes the whole blank, and five lines of it are kept
       back: it goes at the start of a blank the upload waits for. */
    EXPECT_FALSE(lh_os_system_megadrive_upload_has_room_in_lines(&upload, 7168U, 33U));
}

TEST(megadrive_upload, a_run_that_does_not_fit_in_lh_usize_t_is_refused)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, LH_USIZE_T_MAX);

    EXPECT_FALSE(lh_os_system_megadrive_upload_has_room_in_lines(&upload, LH_USIZE_T_MAX, 33U));
}

TEST(megadrive_upload, the_latest_line_of_a_blank_for_the_whole_map)
{
    lh_os_system_megadrive_upload_t upload;
    lh_u32_t phase = 99U;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    /* The 4096 bytes of a plane's map take 22 lines, and the blank keeps five
       back: the flush may start no later than at line 11. */
    EXPECT_TRUE(lh_os_system_megadrive_upload_try_get_latest_phase(&upload, 4096U, &phase));
    EXPECT_EQ(phase, 11u);
}

TEST(megadrive_upload, the_latest_line_of_a_blank_for_the_tiles_of_a_tileset)
{
    lh_os_system_megadrive_upload_t upload;
    lh_u32_t phase = 99U;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    /* 512 bytes take three lines: 512 * 38 = 19456, and three lines of the
       budget are 21504. */
    EXPECT_TRUE(lh_os_system_megadrive_upload_try_get_latest_phase(&upload, 512U, &phase));
    EXPECT_EQ(phase, 30u);
}

TEST(megadrive_upload, no_line_of_a_blank_takes_a_whole_budget)
{
    lh_os_system_megadrive_upload_t upload;
    lh_u32_t phase = 99U;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    EXPECT_FALSE(lh_os_system_megadrive_upload_try_get_latest_phase(&upload, 7168U, &phase));
    EXPECT_EQ(phase, 99u);
    EXPECT_EQ(lh_os_system_megadrive_upload_get_latest_phase(&upload, 4096U), 11u);
}

TEST(megadrive_upload_death, a_run_that_no_blank_takes_fails_the_check)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    LH_EXPECT_CHECK_DEATH(lh_os_system_megadrive_upload_get_latest_phase(&upload, 7168U));
}

TEST(megadrive_upload_death, reserve_refuses_a_run_that_no_blank_takes)
{
    lh_os_system_megadrive_upload_t upload;

    lh_os_system_megadrive_upload_init(&upload, 7168U);

    /* The check comes before the first read of a port, so the host reaches
       it. */
    LH_EXPECT_CHECK_DEATH(lh_os_system_megadrive_upload_reserve(&upload, 7168U));
}
