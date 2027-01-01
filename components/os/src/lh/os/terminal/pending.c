/**
 * @file pending.c
 * @brief ::lh_os_terminal_pending_t.
 */

#include <lh/os/terminal/pending.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/attribute/unused.h>
#include <lh/core/math.h>
#include <lh/core/memory/std.h>

lh_usize_t
lh_os_terminal_pending_get_size(const lh_os_terminal_pending_t *self)
{
    lh_assert_runtime_ref(self);
    return self->size;
}

lh_void
lh_os_terminal_pending_set_size(lh_os_terminal_pending_t *self, lh_usize_t size)
{
    lh_assert_runtime_ref(self);
    self->size = size;
}

lh_char_t *
lh_os_terminal_pending_get_bytes_mut(lh_os_terminal_pending_t *self)
{
    lh_assert_runtime_ref(self);
    return self->bytes;
}

lh_void
lh_os_terminal_pending_init(lh_os_terminal_pending_t *self)
{
    lh_os_terminal_pending_set_size(self, 0U);
}

lh_void
lh_os_terminal_pending_put(lh_os_terminal_pending_t *self, const lh_char_t *bytes, lh_usize_t size)
{
    lh_assert_runtime_ifn(size <= LH_OS_TERMINAL_PENDING_MAX,
                          lh_runtime_error_code_invalid_argument);
    LH_ATTRIBUTE_UNUSED(
        lh_memory_std_copy(lh_os_terminal_pending_get_bytes_mut(self), bytes, size));
    lh_os_terminal_pending_set_size(self, size);
}

lh_usize_t
lh_os_terminal_pending_take(lh_os_terminal_pending_t *self, lh_char_t *out, lh_usize_t size)
{
    const lh_usize_t held = lh_os_terminal_pending_get_size(self);
    const lh_usize_t taken = lh_math_min(held, size);
    lh_char_t *bytes = lh_os_terminal_pending_get_bytes_mut(self);

    LH_ATTRIBUTE_UNUSED(lh_memory_std_copy(out, bytes, taken));
    LH_ATTRIBUTE_UNUSED(lh_memory_std_move(bytes, bytes + taken, held - taken));
    lh_os_terminal_pending_set_size(self, held - taken);
    return taken;
}
