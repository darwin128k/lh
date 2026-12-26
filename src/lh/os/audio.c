/**
 * @file audio.c
 * @brief ::lh_os_audio_t over `lh/os/system/audio.h`.
 */

#include <lh/os/audio.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>
#include <lh/os/system/audio.h>

lh_void
lh_os_audio_init(lh_os_audio_t *self)
{
    lh_os_audio_set_handle(self, LH_OS_SYSTEM_AUDIO_HANDLE_INVALID);
    lh_os_audio_set_frame_size(self, 0U);
}

lh_bool_t
lh_os_audio_is_open(const lh_os_audio_t *self)
{
    return lh_os_audio_get_handle(self) != LH_OS_SYSTEM_AUDIO_HANDLE_INVALID ? lh_bool_true
                                                                             : lh_bool_false;
}

lh_void
lh_os_audio_close(lh_os_audio_t *self)
{
    lh_return_ifn(lh_os_audio_is_open(self));
    lh_os_system_audio_close(lh_os_audio_get_handle(self));
    lh_os_audio_set_handle(self, LH_OS_SYSTEM_AUDIO_HANDLE_INVALID);
}

lh_bool_t
lh_os_audio_open(lh_os_audio_t *self, lh_u32_t rate, lh_u8_t channels)
{
    lh_os_audio_close(self);
    lh_return_if(rate == 0U || channels == 0U || channels > 2U, lh_bool_false);
    lh_os_audio_set_handle(self, lh_os_system_audio_open(rate, channels));
    lh_os_audio_set_frame_size(self, lh_cast_static(lh_u32_t, channels) * 2U);
    return lh_os_audio_is_open(self);
}

lh_ssize_t
lh_os_audio_write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
{
    const lh_os_audio_t *audio = lh_ptr_cast(lh_os_audio_t, self);

    lh_return_if(!lh_os_audio_is_open(audio), LH_OS_RESULT_INVALID);
    const lh_usize_t whole = size - size % lh_os_audio_get_frame_size(audio);

    lh_return_if(whole == 0U, 0);
    lh_assert_runtime_ref(buf);
    return lh_os_system_audio_write(lh_os_audio_get_handle(audio), buf, whole);
}

lh_usize_t
lh_os_audio_get_queued(const lh_os_audio_t *self)
{
    lh_return_if(!lh_os_audio_is_open(self), 0U);
    return lh_os_system_audio_get_queued(lh_os_audio_get_handle(self));
}

lh_void
lh_os_audio_get_writer(lh_os_audio_t *self, lh_io_writer_t *out)
{
    lh_assert_runtime_ref(out);
    lh_assert_runtime_ref(self);
    lh_io_writer_init(out, lh_os_audio_write, self);
}

lh_os_system_audio_handle_t
lh_os_audio_get_handle(const lh_os_audio_t *self)
{
    lh_assert_runtime_ref(self);
    return self->handle;
}

lh_void
lh_os_audio_set_handle(lh_os_audio_t *self, lh_os_system_audio_handle_t handle)
{
    lh_assert_runtime_ref(self);
    self->handle = handle;
}

lh_u32_t
lh_os_audio_get_frame_size(const lh_os_audio_t *self)
{
    lh_assert_runtime_ref(self);
    return self->frame_size;
}

lh_void
lh_os_audio_set_frame_size(lh_os_audio_t *self, lh_u32_t frame_size)
{
    lh_assert_runtime_ref(self);
    self->frame_size = frame_size;
}
