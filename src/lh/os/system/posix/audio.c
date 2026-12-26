/**
 * @file audio.c
 * @brief ALSA backend for `lh/os/system/audio.h`.
 *
 * ALSA's buffer is the queue: a write goes into it, and what is in it is what has not been
 * played. When it runs empty ALSA stops, and has to be told to go on.
 */

#include <lh/os/system/audio.h>

#include <lh/core/attribute/unused.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/return.h>
#include <lh/os/system/posix/alsa.h>

#include <errno.h>

/** Room asked of ALSA, in microseconds. A sound server takes samples a quarter of it at a
   time: with a second of room, a player that keeps a tenth of one ahead starves it. */
#define LH_OS_SYSTEM_POSIX_AUDIO_LATENCY_US 300000U

struct lh_os_system_posix_audio
{
    lh_os_system_posix_snd_pcm_t *pcm;
    unsigned long buffer_size; /* in frames */
    lh_u32_t frame_size;       /* in bytes */
};
typedef struct lh_os_system_posix_audio lh_os_system_posix_audio_t;

lh_os_system_audio_handle_t
lh_os_system_audio_open(lh_u32_t rate, lh_u8_t channels)
{
    const lh_os_system_posix_alsa_t *alsa = lh_os_system_posix_alsa_load();
    unsigned long period_size = 0UL;

    lh_return_if(lh_null_eq(alsa), LH_OS_SYSTEM_AUDIO_HANDLE_INVALID);
    lh_os_system_posix_audio_t *self = lh_ptr_rcast(
        lh_os_system_posix_audio_t, lh_runtime_allocator_try_alloc(sizeof(lh_ptr_deref(self))));

    lh_return_if(lh_null_eq(self), LH_OS_SYSTEM_AUDIO_HANDLE_INVALID);
    self->frame_size = lh_cast_static(lh_u32_t, channels) * 2U;
    if (alsa->snd_pcm_open(lh_addr_of(self->pcm), "default",
                           LH_OS_SYSTEM_POSIX_SND_PCM_STREAM_PLAYBACK,
                           LH_OS_SYSTEM_POSIX_SND_PCM_NONBLOCK) < 0)
    {
        lh_runtime_allocator_free(self);
        return LH_OS_SYSTEM_AUDIO_HANDLE_INVALID;
    }
    if (alsa->snd_pcm_set_params(self->pcm, LH_OS_SYSTEM_POSIX_SND_PCM_FORMAT_S16,
                                 LH_OS_SYSTEM_POSIX_SND_PCM_ACCESS_RW_INTERLEAVED, channels, rate,
                                 1, LH_OS_SYSTEM_POSIX_AUDIO_LATENCY_US) < 0 ||
        alsa->snd_pcm_get_params(self->pcm, lh_addr_of(self->buffer_size),
                                 lh_addr_of(period_size)) < 0)
    {
        LH_ATTRIBUTE_UNUSED(alsa->snd_pcm_close(self->pcm));
        lh_runtime_allocator_free(self);
        return LH_OS_SYSTEM_AUDIO_HANDLE_INVALID;
    }
    return self;
}

lh_void
lh_os_system_audio_close(lh_os_system_audio_handle_t handle)
{
    const lh_os_system_posix_alsa_t *alsa = lh_os_system_posix_alsa_load();

    lh_return_if(handle == LH_OS_SYSTEM_AUDIO_HANDLE_INVALID);
    lh_os_system_posix_audio_t *self = lh_ptr_rcast(lh_os_system_posix_audio_t, handle);

    LH_ATTRIBUTE_UNUSED(alsa->snd_pcm_drop(self->pcm));
    LH_ATTRIBUTE_UNUSED(alsa->snd_pcm_close(self->pcm));
    lh_runtime_allocator_free(self);
}

lh_ssize_t
lh_os_system_audio_write(lh_os_system_audio_handle_t handle, const lh_ptr buf, lh_usize_t size)
{
    lh_assert_runtime_ref(handle);
    const lh_os_system_posix_alsa_t *alsa = lh_os_system_posix_alsa_load();
    lh_os_system_posix_audio_t *self = lh_ptr_rcast(lh_os_system_posix_audio_t, handle);
    const unsigned long frames = size / self->frame_size;
    long written = alsa->snd_pcm_writei(self->pcm, buf, frames);

    if (written < 0 && written != -EAGAIN)
    {
        /* It ran empty since the last write, or the machine slept: start afresh. */
        lh_return_if(alsa->snd_pcm_recover(self->pcm, lh_cast_static(int, written), 1) < 0,
                     LH_OS_RESULT_INVALID);
        written = alsa->snd_pcm_writei(self->pcm, buf, frames);
    }
    lh_return_if(written == -EAGAIN || written == 0, LH_OS_RESULT_PENDING);
    lh_return_if(written < 0, LH_OS_RESULT_INVALID);
    if (alsa->snd_pcm_state(self->pcm) == LH_OS_SYSTEM_POSIX_SND_PCM_STATE_PREPARED)
    {
        /* Left alone, ALSA waits for the whole buffer to fill before the first sample. */
        LH_ATTRIBUTE_UNUSED(alsa->snd_pcm_start(self->pcm));
    }
    return written * lh_cast_static(lh_ssize_t, self->frame_size);
}

lh_usize_t
lh_os_system_audio_get_queued(lh_os_system_audio_handle_t handle)
{
    lh_assert_runtime_ref(handle);
    const lh_os_system_posix_alsa_t *alsa = lh_os_system_posix_alsa_load();
    const lh_os_system_posix_audio_t *self = lh_ptr_rcast(const lh_os_system_posix_audio_t, handle);
    const long room = alsa->snd_pcm_avail_update(self->pcm);

    /* Negative is an output that has stopped, with nothing left; more room than there is
       buffer is one that is about to. */
    lh_return_if(room < 0 || lh_cast_static(unsigned long, room) >= self->buffer_size, 0U);
    return (self->buffer_size - lh_cast_static(unsigned long, room)) * self->frame_size;
}
