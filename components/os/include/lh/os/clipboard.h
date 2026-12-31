/**
 * @file clipboard.h
 * @brief Portable clipboard facade over ::lh_os_clipboard_backend_t: ::lh_os_clipboard_t.
 *
 * Holds a non-owning pointer to a backend table and its opaque context.
 * Compiles and runs identically with or without an operating system: an
 * uninstalled backend or a missing slot safely returns ::lh_bool_false.
 */

#ifndef LH_OS_CLIPBOARD_H
#define LH_OS_CLIPBOARD_H

#include <lh/os/clipboard/backend.h>
#include <lh/os/clipboard/fields.h>

/**
 * @struct lh_os_clipboard
 * @brief Non-owning handle pairing a clipboard backend table with its context.
 */
struct lh_os_clipboard
{
    /** Members: ::lh_os_clipboard_fields. */
    lh_os_clipboard_fields(lh_os_clipboard_backend_t, lh_ptr);
};

/** @copybrief lh_os_clipboard */
typedef struct lh_os_clipboard lh_os_clipboard_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Installed backend table of @p self (level 1), or ::lh_null.
 *
 * @param self Clipboard instance; checked by ::lh_assert_runtime_ref.
 */
const lh_os_clipboard_backend_t *
lh_os_clipboard_get_backend(const lh_os_clipboard_t *self);

/**
 * @brief Store the backend table of @p self (level 1).
 *
 * @param self    Clipboard instance; checked by ::lh_assert_runtime_ref.
 * @param backend Non-owning backend table, or ::lh_null to detach.
 */
lh_void
lh_os_clipboard_set_backend(lh_os_clipboard_t *self, const lh_os_clipboard_backend_t *backend);

/**
 * @brief Opaque backend context of @p self (level 1), or ::lh_null.
 *
 * @param self Clipboard instance; checked by ::lh_assert_runtime_ref.
 */
lh_ptr
lh_os_clipboard_get_context(const lh_os_clipboard_t *self);

/**
 * @brief Store the opaque backend context of @p self (level 1).
 *
 * @param self    Clipboard instance; checked by ::lh_assert_runtime_ref.
 * @param context Caller-owned backend context passed to every slot call.
 */
lh_void
lh_os_clipboard_set_context(lh_os_clipboard_t *self, lh_ptr context);

/**
 * @brief Initialize @p self with @p backend and @p context (level 2).
 *
 * @param self    Clipboard instance; checked by ::lh_assert_runtime_ref.
 * @param backend Non-owning backend table, or ::lh_null.
 * @param context Caller-owned backend context, or ::lh_null.
 */
lh_void
lh_os_clipboard_init(lh_os_clipboard_t *self, const lh_os_clipboard_backend_t *backend,
                     lh_ptr context);

/**
 * @brief Query whether the clipboard currently holds text (level 2).
 *
 * @param self Clipboard instance; checked by ::lh_assert_runtime_ref.
 * @return ::lh_bool_true when text is available; ::lh_bool_false when empty,
 *         no backend is installed, or the `has_text` slot is ::lh_null.
 */
lh_bool_t
lh_os_clipboard_has_text(const lh_os_clipboard_t *self);

/**
 * @brief Read UTF-8 text from the clipboard into @p out_text (level 2).
 *
 * @param self     Clipboard instance; checked by ::lh_assert_runtime_ref.
 * @param out_text Caller-owned string receiving the text; checked by
 *                 ::lh_assert_runtime_ref.
 * @return ::lh_bool_true on success; ::lh_bool_false when no backend is
 *         installed, the `get_text` slot is ::lh_null, or reading fails.
 */
lh_bool_t
lh_os_clipboard_try_get_text(const lh_os_clipboard_t *self, lh_str_t *out_text);

/**
 * @brief Replace the clipboard contents with UTF-8 @p text (level 2).
 *
 * @param self Clipboard instance; checked by ::lh_assert_runtime_ref.
 * @param text UTF-8 text to store.
 * @return ::lh_bool_true on success; ::lh_bool_false when no backend is
 *         installed, the `set_text` slot is ::lh_null, or writing fails.
 */
lh_bool_t
lh_os_clipboard_try_set_text(const lh_os_clipboard_t *self, lh_str_view_t text);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_CLIPBOARD_H */
