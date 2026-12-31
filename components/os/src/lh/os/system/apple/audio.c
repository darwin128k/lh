/**
 * @file audio.c
 * @brief AudioQueue backend for `lh/os/system/audio.h`.
 *
 * As `waveOut` on Windows, an audio queue plays blocks and gives them back, on a thread of
 * its own: a block says there that it is free, and the oldest is the next to be written.
 */

#include <lh/os/system/audio.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/atomic/bool.h>
#include <lh/core/attribute/unused.h>
#include <lh/core/memory.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/return.h>

#include <AudioToolbox/AudioToolbox.h>

/** Writes that can wait to be played at once. */
#define LH_OS_SYSTEM_APPLE_AUDIO_BLOCKS 64U

/** One write: the buffer it is in, and whether the queue still has it. */
struct lh_os_system_apple_audio_block
{
    AudioQueueBufferRef buffer;
    lh_atomic_bool_t queued;
};
typedef struct lh_os_system_apple_audio_block lh_os_system_apple_audio_block_t;

struct lh_os_system_apple_audio
{
    AudioQueueRef queue;
    lh_bool_t started;
    lh_u32_t next; /* the block the next write takes, and so the oldest */
    lh_os_system_apple_audio_block_t blocks[LH_OS_SYSTEM_APPLE_AUDIO_BLOCKS];
};
typedef struct lh_os_system_apple_audio lh_os_system_apple_audio_t;

/** The queue has played @p buffer, whose block is its user data. */
void
lh_os_system_apple_audio_on_played(void *context, AudioQueueRef queue, AudioQueueBufferRef buffer)
{
    LH_ATTRIBUTE_UNUSED(context);
    LH_ATTRIBUTE_UNUSED(queue);
    lh_os_system_apple_audio_block_t *block =
        lh_ptr_rcast(lh_os_system_apple_audio_block_t, buffer->mUserData);

    lh_atomic_bool_set_release(lh_addr_of(block->queued), lh_bool_false);
}

lh_os_system_audio_handle_t
lh_os_system_audio_open(lh_u32_t rate, lh_u8_t channels)
{
    lh_os_system_apple_audio_t *self = lh_ptr_rcast(
        lh_os_system_apple_audio_t, lh_runtime_allocator_try_alloc(sizeof(lh_ptr_deref(self))));

    lh_return_if(lh_null_eq(self), LH_OS_SYSTEM_AUDIO_HANDLE_INVALID);
    lh_memory_set(self, sizeof(lh_ptr_deref(self)), 0);
    for (lh_u32_t i = 0U; i < LH_OS_SYSTEM_APPLE_AUDIO_BLOCKS; ++i)
    {
        lh_atomic_bool_set_relaxed(lh_addr_of(self->blocks[i].queued), lh_bool_false);
    }
    AudioStreamBasicDescription format;

    lh_memory_set(lh_addr_of(format), sizeof(format), 0);
    format.mSampleRate = rate;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags =
        kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked | kAudioFormatFlagsNativeEndian;
    format.mFramesPerPacket = 1U;
    format.mChannelsPerFrame = channels;
    format.mBitsPerChannel = 16U;
    format.mBytesPerFrame = channels * 2U;
    format.mBytesPerPacket = format.mBytesPerFrame;
    /* No run loop: the callback comes on a thread of the queue's own. */
    if (AudioQueueNewOutput(lh_addr_of(format), lh_os_system_apple_audio_on_played, self, NULL,
                            NULL, 0U, lh_addr_of(self->queue)) != noErr)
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
    lh_os_system_apple_audio_t *self = lh_ptr_rcast(lh_os_system_apple_audio_t, handle);

    /* At once, and with the buffers. */
    LH_ATTRIBUTE_UNUSED(AudioQueueDispose(self->queue, true));
    lh_runtime_allocator_free(self);
}

lh_ssize_t
lh_os_system_audio_write(lh_os_system_audio_handle_t handle, const lh_ptr buf, lh_usize_t size)
{
    lh_assert_runtime_ref(handle);
    lh_os_system_apple_audio_t *self = lh_ptr_rcast(lh_os_system_apple_audio_t, handle);
    lh_os_system_apple_audio_block_t *block = lh_addr_of(self->blocks[self->next]);

    lh_return_if(lh_atomic_bool_get_acquire(lh_addr_of(block->queued)), LH_OS_RESULT_PENDING);
    if (block->buffer == NULL || block->buffer->mAudioDataBytesCapacity < size)
    {
        if (block->buffer != NULL)
        {
            LH_ATTRIBUTE_UNUSED(AudioQueueFreeBuffer(self->queue, block->buffer));
            block->buffer = NULL;
        }
        lh_return_if(AudioQueueAllocateBuffer(self->queue, lh_type_cast(UInt32, size),
                                              lh_addr_of(block->buffer)) != noErr,
                     LH_OS_RESULT_INVALID);
        block->buffer->mUserData = block;
    }
    lh_memory_copy(block->buffer->mAudioData, size, buf, size);
    block->buffer->mAudioDataByteSize = lh_type_cast(UInt32, size);
    lh_atomic_bool_set_release(lh_addr_of(block->queued), lh_bool_true);
    if (AudioQueueEnqueueBuffer(self->queue, block->buffer, 0U, NULL) != noErr)
    {
        lh_atomic_bool_set_release(lh_addr_of(block->queued), lh_bool_false);
        return LH_OS_RESULT_INVALID;
    }
    self->next = (self->next + 1U) % LH_OS_SYSTEM_APPLE_AUDIO_BLOCKS;
    if (!self->started)
    {
        /* Once: a queue that ran empty goes on by itself with the next block. */
        lh_return_if(AudioQueueStart(self->queue, NULL) != noErr, LH_OS_RESULT_INVALID);
        self->started = lh_bool_true;
    }
    return lh_type_cast(lh_ssize_t, size);
}

lh_usize_t
lh_os_system_audio_get_queued(lh_os_system_audio_handle_t handle)
{
    lh_assert_runtime_ref(handle);
    lh_os_system_apple_audio_t *self = lh_ptr_rcast(lh_os_system_apple_audio_t, handle);
    lh_usize_t queued = 0U;

    for (lh_u32_t i = 0U; i < LH_OS_SYSTEM_APPLE_AUDIO_BLOCKS; ++i)
    {
        if (lh_atomic_bool_get_acquire(lh_addr_of(self->blocks[i].queued)))
        {
            queued += self->blocks[i].buffer->mAudioDataByteSize;
        }
    }
    return queued;
}
