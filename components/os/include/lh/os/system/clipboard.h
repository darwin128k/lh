/**
 * @file clipboard.h
 * @brief Native OS clipboard contract implemented by each window backend.
 *
 * Provides UTF-8 text access to the platform's system clipboard. Requires
 * ::LH_LIBRARY_OPTION_OS_WINDOW.
 */

#ifndef LH_OS_SYSTEM_CLIPBOARD_H
#define LH_OS_SYSTEM_CLIPBOARD_H

#include <lh/config/require.h>
#include <lh/core/str.h>

lh_config_require(LH_LIBRARY_OPTION_OS_WINDOW, "lh/os/system/clipboard.h");

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Report whether the system clipboard currently holds text.
 *
 * @return ::lh_bool_true when text is available; ::lh_bool_false otherwise.
 */
lh_bool_t
lh_os_system_clipboard_has_text(void);

/**
 * @brief Read the system clipboard's UTF-8 text into @p out_text.
 *
 * @param out_text Caller-owned string receiving the text; must not be ::lh_null.
 * @return ::lh_bool_true on success; ::lh_bool_false when empty or on failure.
 */
lh_bool_t
lh_os_system_clipboard_try_get_text(lh_str_t *out_text);

/**
 * @brief Replace the system clipboard contents with UTF-8 @p text.
 *
 * @param text UTF-8 text to store.
 * @return ::lh_bool_true on success; ::lh_bool_false on failure.
 */
lh_bool_t
lh_os_system_clipboard_try_set_text(lh_str_view_t text);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_SYSTEM_CLIPBOARD_H */
