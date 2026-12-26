/**
 * @file audio.cpp
 * @brief Tests for `lh/os/audio.h`.
 *
 * What is played is silence. A machine with nothing to play on -- a CI machine, for one --
 * has only the answers of a closed output to check, and the rest is skipped there.
 */

#include <gtest/gtest.h>

#include <lh/os/audio.h>
#include <lh/os/tick.h>

#include <chrono>
#include <thread>
#include <vector>

namespace
{

TEST(os_audio, a_closed_output_takes_nothing_and_has_nothing_queued)
{
    lh_os_audio_t audio;
    lh_byte_t samples[4] = {};

    lh_os_audio_init(lh_addr_of(audio));
    EXPECT_FALSE(lh_os_audio_is_open(lh_addr_of(audio)));
    EXPECT_LT(lh_os_audio_write(lh_addr_of(audio), samples, sizeof(samples)), 0);
    EXPECT_EQ(lh_os_audio_get_queued(lh_addr_of(audio)), 0U);
    lh_os_audio_close(lh_addr_of(audio)); /* safe on one that never opened */
}

TEST(os_audio, a_format_that_is_none_is_not_opened)
{
    lh_os_audio_t audio;

    lh_os_audio_init(lh_addr_of(audio));
    EXPECT_FALSE(lh_os_audio_open(lh_addr_of(audio), 0U, 2U));
    EXPECT_FALSE(lh_os_audio_open(lh_addr_of(audio), 48000U, 0U));
    EXPECT_FALSE(lh_os_audio_open(lh_addr_of(audio), 48000U, 3U));
    EXPECT_FALSE(lh_os_audio_is_open(lh_addr_of(audio)));
}

TEST(os_audio, what_is_written_is_queued_and_then_played)
{
    lh_os_audio_t audio;

    lh_os_audio_init(lh_addr_of(audio));
    if (!lh_os_audio_open(lh_addr_of(audio), 48000U, 2U))
    {
        GTEST_SKIP() << "nothing to play on";
    }
    /* 20 ms, and three bytes that are not a frame. */
    std::vector<lh_byte_t> packet(960U * 4U + 3U, lh_type_cast(lh_byte_t, 0));

    ASSERT_EQ(lh_os_audio_write(lh_addr_of(audio), packet.data(), 3U), 0) << "not a whole frame";
    ASSERT_EQ(lh_os_audio_write(lh_addr_of(audio), packet.data(), packet.size()), 960 * 4);
    EXPECT_LE(lh_os_audio_get_queued(lh_addr_of(audio)), 960U * 4U);

    /* Two seconds of sound, never more than a tenth of one ahead: they take about as long
       as they last. Not exactly, because a sound server takes some ahead for itself. */
    const lh_tick_t start = lh_os_tick_ms();
    int written = 1;

    while (written < 100 && lh_os_tick_ms() - start < 10000U)
    {
        if (lh_os_audio_get_queued(lh_addr_of(audio)) < 5U * 960U * 4U)
        {
            ASSERT_EQ(lh_os_audio_write(lh_addr_of(audio), packet.data(), packet.size()), 960 * 4);
            ++written;
            continue;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    EXPECT_EQ(written, 100) << "the output takes sound at its rate";
    EXPECT_GE(lh_os_tick_ms() - start, 1000U) << "and does not throw it away";
    EXPECT_LT(lh_os_tick_ms() - start, 3500U) << "and a tenth of a second ahead is enough";
    while (lh_os_audio_get_queued(lh_addr_of(audio)) != 0U && lh_os_tick_ms() - start < 10000U)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    EXPECT_EQ(lh_os_audio_get_queued(lh_addr_of(audio)), 0U);

    /* An output that ran empty goes on with the next write. */
    ASSERT_EQ(lh_os_audio_write(lh_addr_of(audio), packet.data(), packet.size()), 960 * 4);
    lh_os_audio_close(lh_addr_of(audio));
    EXPECT_FALSE(lh_os_audio_is_open(lh_addr_of(audio)));
}

TEST(os_audio, a_full_output_says_so_and_does_not_wait)
{
    lh_os_audio_t audio;
    lh_io_writer_t writer;

    lh_os_audio_init(lh_addr_of(audio));
    if (!lh_os_audio_open(lh_addr_of(audio), 8000U, 1U))
    {
        GTEST_SKIP() << "nothing to play on";
    }
    lh_os_audio_get_writer(lh_addr_of(audio), lh_addr_of(writer));
    std::vector<lh_byte_t> second(8000U * 2U, lh_type_cast(lh_byte_t, 0));
    lh_ssize_t last = 0;
    const lh_tick_t start = lh_os_tick_ms();

    for (int i = 0; i < 200 && last >= 0; ++i)
    {
        last = lh_io_writer_write(lh_addr_of(writer), second.data(), second.size());
    }
    EXPECT_EQ(last, LH_IO_PENDING);
    EXPECT_LT(lh_os_tick_ms() - start, 2000U);
    lh_os_audio_close(lh_addr_of(audio));
}

} // namespace
