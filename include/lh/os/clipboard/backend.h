/**
 * @file backend.h
 * @brief The contract under a clipboard: ::lh_os_clipboard_backend_t.
 *
 * What ::lh_os_clipboard_t needs from below, as a table of calls: check for
 * text, read UTF-8 text, and write UTF-8 text. On a desktop operating system
 * the system backend (`lh/os/clipboard/backend/system.h`) fills it with
 * AppKit (`NSPasteboard`), Win32 (`CF_UNICODETEXT`), or X11; on an embedded
 * board or in tests the memory backend (`lh/os/clipboard/backend/memory.h`)
 * fills it over a caller-owned ::lh_str_t with no OS at all.
 *
 * Every slot is optional: a ::lh_null slot causes the corresponding
 * ::lh_os_clipboard_t operation to report ::lh_bool_false.
 */

#ifndef LH_OS_CLIPBOARD_BACKEND_H
#define LH_OS_CLIPBOARD_BACKEND_H

#include <lh/os/clipboard/backend/fields.h>
#include <lh/os/clipboard/backend/get_text/fn.h>
#include <lh/os/clipboard/backend/has_text/fn.h>
#include <lh/os/clipboard/backend/set_text/fn.h>

/**
 * @struct lh_os_clipboard_backend
 * @brief The slots a clipboard backend fills.
 */
struct lh_os_clipboard_backend
{
    /** Members: ::lh_os_clipboard_backend_fields. */
    lh_os_clipboard_backend_fields(lh_os_clipboard_backend_has_text_fn,
                                   lh_os_clipboard_backend_get_text_fn,
                                   lh_os_clipboard_backend_set_text_fn);
};

/** @copybrief lh_os_clipboard_backend */
typedef struct lh_os_clipboard_backend lh_os_clipboard_backend_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The `has_text` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @return The call, or ::lh_null when the backend does not provide it.
 */
lh_os_clipboard_backend_has_text_fn *
lh_os_clipboard_backend_get_has_text(const lh_os_clipboard_backend_t *self);

/**
 * @brief Store the `has_text` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @param fn   The call, or ::lh_null when not provided.
 */
lh_void
lh_os_clipboard_backend_set_has_text(lh_os_clipboard_backend_t *self,
                                     lh_os_clipboard_backend_has_text_fn *fn);

/**
 * @brief The `get_text` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @return The call, or ::lh_null when the backend does not provide it.
 */
lh_os_clipboard_backend_get_text_fn *
lh_os_clipboard_backend_get_get_text(const lh_os_clipboard_backend_t *self);

/**
 * @brief Store the `get_text` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @param fn   The call, or ::lh_null when not provided.
 */
lh_void
lh_os_clipboard_backend_set_get_text(lh_os_clipboard_backend_t *self,
                                     lh_os_clipboard_backend_get_text_fn *fn);

/**
 * @brief The `set_text` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @return The call, or ::lh_null when the backend does not provide it.
 */
lh_os_clipboard_backend_set_text_fn *
lh_os_clipboard_backend_get_set_text(const lh_os_clipboard_backend_t *self);

/**
 * @brief Store the `set_text` slot of @p self (level 1).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 * @param fn   The call, or ::lh_null when not provided.
 */
lh_void
lh_os_clipboard_backend_set_set_text(lh_os_clipboard_backend_t *self,
                                     lh_os_clipboard_backend_set_text_fn *fn);

/**
 * @brief Clear all slots of @p self to ::lh_null (level 2).
 *
 * @param self The table; checked by ::lh_assert_runtime_ref.
 */
lh_void
lh_os_clipboard_backend_init(lh_os_clipboard_backend_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_CLIPBOARD_BACKEND_H */
