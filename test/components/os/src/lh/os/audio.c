/**
 * @file audio.c
 * @brief Tests for `lh/os/audio.h`.
 *
 * What is played is silence. A machine with nothing to play on -- a CI machine, for one --
 * has only the answers of a closed output to check, and the rest is skipped there.
 */

#include <string.h>

#include <lh/os/audio.h>
#include <lh/os/thread.h>
#include <lh/os/tick.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
os_audio_a_closed_output_takes_nothing_and_has_nothing_queued(lh_test_t *test)
{
    lh_os_audio_t audio;
    lh_byte_t samples[4] = {0};

    lh_os_audio_init(lh_addr_of(audio));
    lh_test_check(test, !lh_os_audio_is_open(lh_addr_of(audio)));
    lh_test_check_lt(test, lh_os_audio_write(lh_addr_of(audio), samples, sizeof(samples)), 0);
    lh_test_check_eq(test, lh_os_audio_get_queued(lh_addr_of(audio)), 0U);
    lh_os_audio_close(lh_addr_of(audio)); /* safe on one that never opened */
}

lh_void
os_audio_a_format_that_is_none_is_not_opened(lh_test_t *test)
{
    lh_os_audio_t audio;

    lh_os_audio_init(lh_addr_of(audio));
    lh_test_check(test, !lh_os_audio_open(lh_addr_of(audio), 0U, 2U));
    lh_test_check(test, !lh_os_audio_open(lh_addr_of(audio), 48000U, 0U));
    lh_test_check(test, !lh_os_audio_open(lh_addr_of(audio), 48000U, 3U));
    lh_test_check(test, !lh_os_audio_is_open(lh_addr_of(audio)));
}

lh_void
os_audio_what_is_written_is_queued_and_then_played(lh_test_t *test)
{
    lh_os_audio_t audio;

    lh_os_audio_init(lh_addr_of(audio));
    if (!lh_os_audio_open(lh_addr_of(audio), 48000U, 2U))
    {
        lh_test_skip(test, "nothing to play on");
        return;
    }
    /* 20 ms, and three bytes that are not a frame. */
    lh_byte_t packet[960U * 4U + 3U];

    memset(packet, lh_type_cast(lh_byte_t, 0), sizeof(packet));

    /* Not a whole frame. */
    lh_test_require_eq(test, lh_os_audio_write(lh_addr_of(audio), packet, 3U), 0);
    lh_test_require_eq(test, lh_os_audio_write(lh_addr_of(audio), packet, sizeof(packet)), 960 * 4);
    lh_test_check_le(test, lh_os_audio_get_queued(lh_addr_of(audio)), 960U * 4U);

    /* Two seconds of sound, never more than a tenth of one ahead: they take about as long
       as they last. Not exactly, because a sound server takes some ahead for itself. */
    const lh_tick_t start = lh_os_tick_ms();
    int written = 1;

    while (written < 100 && lh_os_tick_ms() - start < 10000U)
    {
        if (lh_os_audio_get_queued(lh_addr_of(audio)) < 5U * 960U * 4U)
        {
            lh_test_require_eq(test, lh_os_audio_write(lh_addr_of(audio), packet, sizeof(packet)),
                               960 * 4);
            ++written;
            continue;
        }
        lh_os_thread_sleep(5);
    }
    /* The output takes sound at its rate. */
    lh_test_check_eq(test, written, 100);
    /* And does not throw it away. */
    lh_test_check_ge(test, lh_os_tick_ms() - start, 1000U);
    /* And a tenth of a second ahead is enough. */
    lh_test_check_lt(test, lh_os_tick_ms() - start, 3500U);
    while (lh_os_audio_get_queued(lh_addr_of(audio)) != 0U && lh_os_tick_ms() - start < 10000U)
    {
        lh_os_thread_sleep(5);
    }
    lh_test_check_eq(test, lh_os_audio_get_queued(lh_addr_of(audio)), 0U);

    /* An output that ran empty goes on with the next write. */
    lh_test_require_eq(test, lh_os_audio_write(lh_addr_of(audio), packet, sizeof(packet)), 960 * 4);
    lh_os_audio_close(lh_addr_of(audio));
    lh_test_check(test, !lh_os_audio_is_open(lh_addr_of(audio)));
}

lh_void
os_audio_a_full_output_says_so_and_does_not_wait(lh_test_t *test)
{
    lh_os_audio_t audio;
    lh_io_writer_t writer;

    lh_os_audio_init(lh_addr_of(audio));
    if (!lh_os_audio_open(lh_addr_of(audio), 8000U, 1U))
    {
        lh_test_skip(test, "nothing to play on");
        return;
    }
    lh_os_audio_get_writer(lh_addr_of(audio), lh_addr_of(writer));
    lh_byte_t second[8000U * 2U];

    memset(second, lh_type_cast(lh_byte_t, 0), sizeof(second));
    lh_ssize_t last = 0;
    const lh_tick_t start = lh_os_tick_ms();

    for (int i = 0; i < 200 && last >= 0; ++i)
    {
        last = lh_io_writer_write(lh_addr_of(writer), second, sizeof(second));
    }
    lh_test_check_eq(test, last, LH_IO_PENDING);
    lh_test_check_lt(test, lh_os_tick_ms() - start, 2000U);
    lh_os_audio_close(lh_addr_of(audio));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_audio, a_closed_output_takes_nothing_and_has_nothing_queued),
    lh_test_entry_of(os_audio, a_format_that_is_none_is_not_opened),
    lh_test_entry_of(os_audio, what_is_written_is_queued_and_then_played),
    lh_test_entry_of(os_audio, a_full_output_says_so_and_does_not_wait),
};

const lh_test_list_t lh_os_audio_tests = lh_test_list_initializer(entries);
