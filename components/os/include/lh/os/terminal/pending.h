/**
 * @file pending.h
 * @brief ::lh_os_terminal_pending_t — the bytes of one character between two calls.
 *
 * A caller cuts its text where it likes, also inside a character, and a console that
 * speaks UTF-16 takes and gives whole characters only. What is left of one waits here:
 * written bytes until the rest of the character comes, read bytes until the caller has
 * room for them. It never holds more than one character, so it needs no allocation.
 */

#ifndef LH_OS_TERMINAL_PENDING_H
#define LH_OS_TERMINAL_PENDING_H

#include <lh/core/char.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/size.h>
#include <lh/core/void.h>
#include <lh/os/terminal/pending/fields.h>

/**
 * @def LH_OS_TERMINAL_PENDING_MAX
 * @brief The longest character in UTF-8, in bytes.
 */
#define LH_OS_TERMINAL_PENDING_MAX 4U

/**
 * @struct lh_os_terminal_pending
 * @brief Bytes of one character.
 */
struct lh_os_terminal_pending
{
    /** Members: ::lh_os_terminal_pending_fields. */
    lh_os_terminal_pending_fields(lh_char_t, lh_usize_t, LH_OS_TERMINAL_PENDING_MAX);
};
/** @copybrief lh_os_terminal_pending */
typedef struct lh_os_terminal_pending lh_os_terminal_pending_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief How many bytes wait (level 1).
 *
 * @param self The bytes; checked by ::lh_assert_runtime_ref.
 */
lh_usize_t
lh_os_terminal_pending_get_size(const lh_os_terminal_pending_t *self);

/**
 * @brief Store how many bytes wait (level 1).
 *
 * A level-1 setter: the value is stored as given and is not validated.
 *
 * @param self The bytes; checked by ::lh_assert_runtime_ref.
 * @param size The new value.
 */
lh_void
lh_os_terminal_pending_set_size(lh_os_terminal_pending_t *self, lh_usize_t size);

/**
 * @brief The room for the bytes, ::LH_OS_TERMINAL_PENDING_MAX of them (level 1).
 *
 * @param self The bytes; checked by ::lh_assert_runtime_ref.
 * @return The member itself, never ::lh_null.
 */
lh_char_t *
lh_os_terminal_pending_get_bytes_mut(lh_os_terminal_pending_t *self);

/**
 * @brief Start with nothing waiting.
 */
lh_void
lh_os_terminal_pending_init(lh_os_terminal_pending_t *self);

/**
 * @brief Keep @p size bytes instead of what was kept before.
 *
 * @param self  The bytes.
 * @param bytes What to keep; read only when @p size is not `0`.
 * @param size  At most ::LH_OS_TERMINAL_PENDING_MAX; checked by ::lh_assert_runtime.
 */
lh_void
lh_os_terminal_pending_put(lh_os_terminal_pending_t *self, const lh_char_t *bytes, lh_usize_t size);

/**
 * @brief Move up to @p size bytes, the oldest first, into @p out.
 *
 * @param self The bytes; those that did not fit keep waiting.
 * @param out  Where to; written only when something waits.
 * @param size Room in @p out.
 * @return How many were moved, `0` when nothing waits.
 */
lh_usize_t
lh_os_terminal_pending_take(lh_os_terminal_pending_t *self, lh_char_t *out, lh_usize_t size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_TERMINAL_PENDING_H */
