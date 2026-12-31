/**
 * @file audio.c
 * @brief Win32 backend for `lh/os/system/audio.h`: `waveOut`.
 *
 * `waveOut` plays blocks: each write is copied into one of ours, which is the driver's
 * until it has been played. The blocks go round, so the oldest is always the next to come
 * back, and no callback on a thread of the driver's is needed to know that it has.
 */

#include <lh/os/system/audio.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/attribute/unused.h>
#include <lh/core/memory.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/return.h>
#include <lh/os/system/win/winmm.h>

/** Writes that can wait to be played at once. */
#define LH_OS_SYSTEM_WIN_AUDIO_BLOCKS 64U

/** One write: what the driver is told of it, and the room its samples have. */
struct lh_os_system_win_audio_block
{
    lh_os_system_win_wavehdr_t header;
    lh_usize_t capacity;
    lh_bool_t busy;
};
typedef struct lh_os_system_win_audio_block lh_os_system_win_audio_block_t;

struct lh_os_system_win_audio
{
    lh_os_system_win_hwaveout_t out;
    lh_u32_t next; /* the block the next write takes, and so the oldest */
    lh_os_system_win_audio_block_t blocks[LH_OS_SYSTEM_WIN_AUDIO_BLOCKS];
};
typedef struct lh_os_system_win_audio lh_os_system_win_audio_t;

/** Take @p block back from the driver, which has played it. */
lh_void
lh_os_system_win_audio_reclaim(lh_os_system_win_audio_t *self,
                               lh_os_system_win_audio_block_t *block)
{
    LH_ATTRIBUTE_UNUSED(
        waveOutUnprepareHeader(self->out, lh_addr_of(block->header), sizeof(block->header)));
    block->busy = lh_bool_false;
}

/** Whether @p block is waiting to be played or being played. The flags are the driver's to
   change, on a thread of its own. */
lh_bool_t
lh_os_system_win_audio_is_queued(const lh_os_system_win_audio_block_t *block)
{
    const volatile lh_os_system_win_dword_t *flags = lh_addr_of(block->header.dwFlags);

    return lh_type_cast(lh_bool_t,
                        block->busy && (lh_ptr_deref(flags) & LH_OS_SYSTEM_WIN_WHDR_DONE) == 0U);
}

lh_os_system_audio_handle_t
lh_os_system_audio_open(lh_u32_t rate, lh_u8_t channels)
{
    lh_os_system_win_audio_t *self = lh_ptr_rcast(
        lh_os_system_win_audio_t, lh_runtime_allocator_try_alloc(sizeof(lh_ptr_deref(self))));

    lh_return_if(lh_null_eq(self), LH_OS_SYSTEM_AUDIO_HANDLE_INVALID);
    lh_memory_set(self, sizeof(lh_ptr_deref(self)), 0);
    lh_os_system_win_waveformatex_t format;

    lh_memory_set(lh_addr_of(format), sizeof(format), 0);
    format.wFormatTag = LH_OS_SYSTEM_WIN_WAVE_FORMAT_PCM;
    format.nChannels = channels;
    format.nSamplesPerSec = rate;
    format.wBitsPerSample = 16U;
    format.nBlockAlign = lh_type_cast(lh_os_system_win_word_t, channels * 2U);
    format.nAvgBytesPerSec = rate * format.nBlockAlign;
    if (waveOutOpen(lh_addr_of(self->out), LH_OS_SYSTEM_WIN_WAVE_MAPPER, lh_addr_of(format), 0U, 0U,
                    LH_OS_SYSTEM_WIN_CALLBACK_NULL) != LH_OS_SYSTEM_WIN_MMSYSERR_NOERROR)
    {
        lh_runtime_allocator_free(self);
        return LH_OS_SYSTEM_AUDIO_HANDLE_INVALID;
    }
    return self;
}

lh_void
lh_os_system_audio_close(lh_os_system_audio_handle_t handle)
{
    lh_return_if(handle == LH_OS_SYSTEM_AUDIO_HANDLE_INVALID);
    lh_os_system_win_audio_t *self = lh_ptr_rcast(lh_os_system_win_audio_t, handle);

    LH_ATTRIBUTE_UNUSED(waveOutReset(self->out));
    for (lh_u32_t i = 0U; i < LH_OS_SYSTEM_WIN_AUDIO_BLOCKS; ++i)
    {
        if (self->blocks[i].busy)
        {
            lh_os_system_win_audio_reclaim(self, lh_addr_of(self->blocks[i]));
        }
        lh_runtime_allocator_free(self->blocks[i].header.lpData);
    }
    LH_ATTRIBUTE_UNUSED(waveOutClose(self->out));
    lh_runtime_allocator_free(self);
}

lh_ssize_t
lh_os_system_audio_write(lh_os_system_audio_handle_t handle, const lh_ptr buf, lh_usize_t size)
{
    lh_assert_runtime_ref(handle);
    lh_os_system_win_audio_t *self = lh_ptr_rcast(lh_os_system_win_audio_t, handle);
    lh_os_system_win_audio_block_t *block = lh_addr_of(self->blocks[self->next]);

    lh_return_if(lh_os_system_win_audio_is_queued(block), LH_OS_RESULT_PENDING);
    if (block->busy)
    {
        lh_os_system_win_audio_reclaim(self, block);
    }
    if (block->capacity < size)
    {
        lh_ptr data = lh_runtime_allocator_try_alloc(size);

        lh_return_if(lh_null_eq(data), LH_OS_RESULT_INVALID);
        lh_runtime_allocator_free(block->header.lpData);
        block->header.lpData = data;
        block->capacity = size;
    }
    lh_memory_copy(block->header.lpData, size, buf, size);
    block->header.dwBufferLength = lh_type_cast(lh_os_system_win_dword_t, size);
    block->header.dwFlags = 0UL;
    lh_return_if(waveOutPrepareHeader(self->out, lh_addr_of(block->header),
                                      sizeof(block->header)) != LH_OS_SYSTEM_WIN_MMSYSERR_NOERROR,
                 LH_OS_RESULT_INVALID);
    block->busy = lh_bool_true;
    if (waveOutWrite(self->out, lh_addr_of(block->header), sizeof(block->header)) !=
        LH_OS_SYSTEM_WIN_MMSYSERR_NOERROR)
    {
        lh_os_system_win_audio_reclaim(self, block);
        return LH_OS_RESULT_INVALID;
    }
    self->next = (self->next + 1U) % LH_OS_SYSTEM_WIN_AUDIO_BLOCKS;
    return lh_type_cast(lh_ssize_t, size);
}

lh_usize_t
lh_os_system_audio_get_queued(lh_os_system_audio_handle_t handle)
{
    lh_assert_runtime_ref(handle);
    const lh_os_system_win_audio_t *self = lh_ptr_rcast(const lh_os_system_win_audio_t, handle);
    lh_usize_t queued = 0U;

    for (lh_u32_t i = 0U; i < LH_OS_SYSTEM_WIN_AUDIO_BLOCKS; ++i)
    {
        if (lh_os_system_win_audio_is_queued(lh_addr_of(self->blocks[i])))
        {
            queued += self->blocks[i].header.dwBufferLength;
        }
    }
    return queued;
}
