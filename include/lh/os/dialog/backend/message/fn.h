/**
 * @file fn.h
 * @brief Function type ::lh_os_dialog_backend_message_fn.
 */

#ifndef LH_OS_DIALOG_BACKEND_MESSAGE_FN_H
#define LH_OS_DIALOG_BACKEND_MESSAGE_FN_H

#include <lh/core/str/view.h>
#include <lh/os/dialog/buttons.h>
#include <lh/os/dialog/choice.h>

struct lh_os_window;

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_os_dialog_backend_message_fn
 * @brief Show a modal message/confirmation dialog and return the user's choice.
 *
 * @param context Backend-owned context pointer.
 * @param owner   Optional parent window (may be ::lh_null).
 * @param title   Dialog title (UTF-8).
 * @param text    Body message text (UTF-8).
 * @param buttons Which button combination to display.
 * @return User's choice, or ::lh_os_dialog_choice_none on failure.
 */
typedef lh_os_dialog_choice_t(lh_os_dialog_backend_message_fn)(
    lh_ptr context, struct lh_os_window *owner, lh_str_view_t title, lh_str_view_t text,
    lh_os_dialog_buttons_t buttons);

LH_COMPILER_EXTERN_C_END

#endif /* LH_OS_DIALOG_BACKEND_MESSAGE_FN_H */
