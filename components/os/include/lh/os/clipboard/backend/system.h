/**
 * @file system.h
 * @brief The system backend of a clipboard: ::lh_os_clipboard_backend_t over
 *        `lh/os/system/clipboard.h`.
 *
 * Bridges the portable clipboard contract to the platform's native clipboard
 * (AppKit `NSPasteboard` on macOS, `CF_UNICODETEXT` on Windows, or POSIX/X11).
 * The context pointer is not used and may be ::lh_null.
 *
 * Requires ::LH_LIBRARY_OPTION_OS_WINDOW.
 */

#ifndef LH_OS_CLIPBOARD_BACKEND_SYSTEM_H
#define LH_OS_CLIPBOARD_BACKEND_SYSTEM_H

#include <lh/config/require.h>
#include <lh/os/clipboard/backend.h>

lh_config_require(LH_LIBRARY_OPTION_OS_WINDOW, "lh/os/clipboard/backend/system.h");

LH_COMPILER_EXTERN_C_BEGIN

/** @brief `has_text`: ::lh_os_system_clipboard_has_text. */
lh_bool_t
lh_os_clipboard_backend_system_has_text(lh_ptr context);

/** @brief `get_text`: ::lh_os_system_clipboard_try_get_text. */
lh_bool_t
lh_os_clipboard_backend_system_get_text(lh_ptr context, lh_str_t *out_text);

/** @brief `set_text`: ::lh_os_system_clipboard_try_set_text. */
lh_bool_t
lh_os_clipboard_backend_system_set_text(lh_ptr context, lh_str_view_t text);

/**
 * @brief Populate @p backend with the system clipboard slots.
 *
 * @param backend Table to initialize; checked by ::lh_assert_runtime_ref.
 */
lh_void
lh_os_clipboard_backend_system_init(lh_os_clipboard_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_CLIPBOARD_BACKEND_SYSTEM_H */
