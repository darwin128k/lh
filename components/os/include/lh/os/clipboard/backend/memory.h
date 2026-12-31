/**
 * @file memory.h
 * @brief In-memory (OS-free) backend for ::lh_os_clipboard_backend_t.
 *
 * Stores clipboard text inside a caller-owned ::lh_str_t passed as the
 * backend context. Works identically on desktop, embedded boards with no OS,
 * and unit tests.
 */

#ifndef LH_OS_CLIPBOARD_BACKEND_MEMORY_H
#define LH_OS_CLIPBOARD_BACKEND_MEMORY_H

#include <lh/os/clipboard/backend.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief `has_text`: returns ::lh_bool_true when the ::lh_str_t at @p context
 *        is non-empty.
 */
lh_bool_t
lh_os_clipboard_backend_memory_has_text(lh_ptr context);

/**
 * @brief `get_text`: copies the ::lh_str_t at @p context into @p out_text.
 *
 * @return ::lh_bool_false when @p context or @p out_text is ::lh_null, or the
 *         stored string is empty.
 */
lh_bool_t
lh_os_clipboard_backend_memory_get_text(lh_ptr context, lh_str_t *out_text);

/**
 * @brief `set_text`: replaces the ::lh_str_t at @p context with @p text.
 *
 * @return ::lh_bool_false when @p context is ::lh_null.
 */
lh_bool_t
lh_os_clipboard_backend_memory_set_text(lh_ptr context, lh_str_view_t text);

/**
 * @brief Populate @p backend with the in-memory clipboard slots.
 *
 * The caller supplies an initialized ::lh_str_t * as @p context when calling
 * ::lh_os_clipboard_init.
 *
 * @param backend Table to initialize; checked by ::lh_assert_runtime_ref.
 */
lh_void
lh_os_clipboard_backend_memory_init(lh_os_clipboard_backend_t *backend);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_CLIPBOARD_BACKEND_MEMORY_H */
