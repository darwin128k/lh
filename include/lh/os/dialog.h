/**
 * @file dialog.h
 * @brief Portable file/folder dialog facade over ::lh_os_dialog_backend_t:
 *        ::lh_os_dialog_t.
 *
 * Holds a non-owning pointer to a backend table and its opaque context.
 * Compiles and runs identically with or without an operating system: an
 * uninstalled backend or a missing slot safely returns ::lh_bool_false.
 */

#ifndef LH_OS_DIALOG_H
#define LH_OS_DIALOG_H

#include <lh/os/dialog/backend.h>
#include <lh/os/dialog/fields.h>

/**
 * @struct lh_os_dialog
 * @brief Non-owning handle pairing a dialog backend table with its context.
 */
struct lh_os_dialog
{
    /** Members: ::lh_os_dialog_fields. */
    lh_os_dialog_fields(lh_os_dialog_backend_t, lh_ptr);
};

/** @copybrief lh_os_dialog */
typedef struct lh_os_dialog lh_os_dialog_t;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Installed backend table of @p self (level 1), or ::lh_null.
 *
 * @param self Dialog instance; checked by ::lh_assert_runtime_ref.
 */
const lh_os_dialog_backend_t *
lh_os_dialog_get_backend(const lh_os_dialog_t *self);

/**
 * @brief Store the backend table of @p self (level 1).
 *
 * @param self    Dialog instance; checked by ::lh_assert_runtime_ref.
 * @param backend Non-owning backend table, or ::lh_null to detach.
 */
lh_void
lh_os_dialog_set_backend(lh_os_dialog_t *self, const lh_os_dialog_backend_t *backend);

/**
 * @brief Opaque backend context of @p self (level 1), or ::lh_null.
 *
 * @param self Dialog instance; checked by ::lh_assert_runtime_ref.
 */
lh_ptr
lh_os_dialog_get_context(const lh_os_dialog_t *self);

/**
 * @brief Store the opaque backend context of @p self (level 1).
 *
 * @param self    Dialog instance; checked by ::lh_assert_runtime_ref.
 * @param context Caller-owned backend context passed to every slot call.
 */
lh_void
lh_os_dialog_set_context(lh_os_dialog_t *self, lh_ptr context);

/**
 * @brief Initialize @p self with @p backend and @p context (level 2).
 *
 * @param self    Dialog instance; checked by ::lh_assert_runtime_ref.
 * @param backend Non-owning backend table, or ::lh_null.
 * @param context Caller-owned backend context, or ::lh_null.
 */
lh_void
lh_os_dialog_init(lh_os_dialog_t *self, const lh_os_dialog_backend_t *backend, lh_ptr context);

/**
 * @brief Ask the user to pick an existing file (level 2).
 *
 * @param self         Dialog instance; checked by ::lh_assert_runtime_ref.
 * @param owner        Optional parent window (may be ::lh_null).
 * @param title        Optional dialog title (empty uses platform default).
 * @param filter_label Optional filter name (e.g. `"Markdown"`).
 * @param extensions   Optional `;`-separated extensions without dots
 *                     (e.g. `"md;markdown;txt"`).
 * @param out_path     Caller-owned string receiving the UTF-8 path; checked
 *                     by ::lh_assert_runtime_ref.
 * @return ::lh_bool_true when a file was selected; ::lh_bool_false otherwise.
 */
lh_bool_t
lh_os_dialog_try_open_file(const lh_os_dialog_t *self, lh_os_window_t *owner, lh_str_view_t title,
                           lh_str_view_t filter_label, lh_str_view_t extensions,
                           lh_str_t *out_path);

/**
 * @brief Ask the user for a destination file path (level 2).
 *
 * @param self         Dialog instance; checked by ::lh_assert_runtime_ref.
 * @param owner        Optional parent window (may be ::lh_null).
 * @param title        Optional dialog title (empty uses platform default).
 * @param default_name Optional suggested file name.
 * @param filter_label Optional filter name.
 * @param extensions   Optional `;`-separated extensions without dots.
 * @param out_path     Caller-owned string receiving the UTF-8 path; checked
 *                     by ::lh_assert_runtime_ref.
 * @return ::lh_bool_true when a path was confirmed; ::lh_bool_false otherwise.
 */
lh_bool_t
lh_os_dialog_try_save_file(const lh_os_dialog_t *self, lh_os_window_t *owner, lh_str_view_t title,
                           lh_str_view_t default_name, lh_str_view_t filter_label,
                           lh_str_view_t extensions, lh_str_t *out_path);

/**
 * @brief Ask the user to pick an existing folder (level 2).
 *
 * @param self     Dialog instance; checked by ::lh_assert_runtime_ref.
 * @param owner    Optional parent window (may be ::lh_null).
 * @param title    Optional dialog title (empty uses platform default).
 * @param out_path Caller-owned string receiving the UTF-8 path; checked
 *                 by ::lh_assert_runtime_ref.
 * @return ::lh_bool_true when a folder was selected; ::lh_bool_false otherwise.
 */
lh_bool_t
lh_os_dialog_try_open_folder(const lh_os_dialog_t *self, lh_os_window_t *owner, lh_str_view_t title,
                             lh_str_t *out_path);

/**
 * @brief Show a modal message or confirmation dialog (level 2).
 *
 * Returns ::lh_os_dialog_choice_none when @p self has no backend or no `message`
 * slot.
 *
 * @param self    Dialog instance; checked by ::lh_assert_runtime_ref.
 * @param owner   Optional parent window (may be ::lh_null).
 * @param title   Dialog title (UTF-8).
 * @param text    Body message text (UTF-8).
 * @param buttons Which button combination to display.
 * @return User's choice, or ::lh_os_dialog_choice_none.
 */
lh_os_dialog_choice_t
lh_os_dialog_message(const lh_os_dialog_t *self, lh_os_window_t *owner, lh_str_view_t title,
                     lh_str_view_t text, lh_os_dialog_buttons_t buttons);

/**
 * @brief Show a modal `Yes` / `No` confirmation dialog (level 3).
 *
 * Delegates to ::lh_os_dialog_message with ::lh_os_dialog_buttons_yes_no.
 *
 * @param self  Dialog instance; checked by ::lh_assert_runtime_ref.
 * @param owner Optional parent window (may be ::lh_null).
 * @param title Dialog title (UTF-8).
 * @param text  Body question text (UTF-8).
 * @return ::lh_bool_true only when the user chose ::lh_os_dialog_choice_yes.
 */
lh_bool_t
lh_os_dialog_confirm(const lh_os_dialog_t *self, lh_os_window_t *owner, lh_str_view_t title,
                     lh_str_view_t text);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_DIALOG_H */
